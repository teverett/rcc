"""Verifies main.raw's console I/O through the H89's onboard 8250-compatible UART (data port
$E8, line status register $ED - see src/rt/h89/h89.h's own header comment), run on a real,
independent Z80 core (z80-python).

Two things are checked, covering both directions of h89.c's console I/O:
  1. h89_puts() writes "HELLO, WORLD!\\r\\n" to the data port one byte at a time, busy-waiting
     on LSR bit 0x20 (THRE) before each - the virtual UART below always reports THRE set, so the
     loop never blocks.
  2. h89_getc() then busy-waits on LSR bit 0x01 (DR) and reads one byte back from the data port
     - the virtual UART always reports DR set and returns a fixed byte ('A') - and main.c's own
     h89_putc(c) echoes that byte straight back out, so it must be the last byte captured.

No ROM/BIOS needs faking: h89.c only ever reaches the UART through plain IN/OUT.

Usage: test.py MAINRAW
"""
import sys

from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()

base = 0x0100
memory = bytearray(0x10000)
memory[base:base + len(data)] = data

output = bytearray()
INPUT_BYTE = ord("A")


def read_port(port):
    if port & 0xFF == 0xED:  # H89_UART_LSR: THRE and DR both set
        return 0x21
    if port & 0xFF == 0xE8:  # H89_UART_DATA
        return INPUT_BYTE
    return 0x00


def write_port(port, value):
    if port & 0xFF == 0xE8:  # H89_UART_DATA
        output.append(value)


cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=read_port, write_port=write_port)
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:  # "halt: jp halt"
        break
else:
    raise SystemExit("simulator never reached the halt loop (step limit exceeded)")

assert bytes(output[:-1]) == b"HELLO, WORLD!\r\n", output
assert output[-1] == INPUT_BYTE, output
print("PASS")
