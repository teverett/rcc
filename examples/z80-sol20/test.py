"""Verifies main.raw writes "HELLO, WORLD!\r\n" out through the Sol-20's SDI serial port, run on
a real, independent Z80 core (z80-python).

This virtual SDI UART always reports TBRE (transmitter buffer register empty) set and DR (data
ready) clear - sol20.c's sol20_sdi_putc() busy-waits on the first before every write, so the loop
never blocks; nothing here ever calls sol20_sdi_getc() or the keyboard, so DR and the auxiliary
status port are never read. Every byte main.raw writes to the SDI data port is captured in order
and compared against the expected string - no ROM/monitor to fake, since sol20.c only ever
reaches the SDI port through plain IN/OUT.

Usage: test.py MAINRAW
"""
import sys

from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()

base = 0x8000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data

output = bytearray()


def read_port(port):
    if port & 0xFF == 0xF8:  # SOL20_SDI_STATUS: TBRE set, DR clear
        return 0x80
    return 0x00


def write_port(port, value):
    if port & 0xFF == 0xF9:  # SOL20_SDI_DATA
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

assert bytes(output) == b"HELLO, WORLD!\r\n", output
print("PASS")
