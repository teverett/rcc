"""Verifies main.hex writes "HELLO, WORLD!\r\n" out through the Intellec 8/MOD 80's console UART,
run on a real, independent Z80 core (z80-python) standing in for the 8080 - valid since the Z80
is object-code compatible with the 8080 (see src/codegen/i8080/I8080Assembler.h's own header
comment, and tests/run_tests.sh's own check_8080() for the same substitution).

main.hex is the Intel HEX ASCII file a real MOD 80's monitor `R`(ead) command would load off
paper tape (see src/fileformat/hex/IntelHexFormat.h's own header comment and docs/platforms.md's
own MOD 80 entry) - this script parses it itself, independently of rcc's own IntelHexFormatReader,
and pokes the decoded bytes straight into the simulator's memory at their own recorded addresses,
the same effect loading real tape would have.

This virtual UART always reports both ready bits clear (RXRDY and TXRDY, status port $01) -
mod80.c's mod80_putc() busy-waits on TXRDY before every write, so the loop never blocks; nothing
here ever calls mod80_getc(), so RXRDY is never checked. Every byte main.hex's own program
writes to the data port ($00) is complemented by the monitor's own convention (see mod80.h), so
this script un-complements each one before appending it, then compares the result against the
expected string.

z80-python models real 8080/Z80 hardware's own `IN A,(n)`/`OUT (n),A` bus behavior: the port it
hands `read_port`/`write_port` has the immediate `n` in its low byte and whatever's in the
accumulator in its high byte, not just the bare 8-bit port number - so both callbacks below mask
with `& 0xFF` before comparing against $00/$01.

Usage: test.py MAINHEX
"""
import sys

from z80_python import Z80CPU


def load_intel_hex(path):
    memory = bytearray(0x10000)
    saw_eof = False
    with open(path) as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            assert line[0] == ":", f"bad record (no leading ':'): {line!r}"
            count = int(line[1:3], 16)
            addr = int(line[3:7], 16)
            rectype = int(line[7:9], 16)
            data = bytes.fromhex(line[9:9 + count * 2])
            checksum = int(line[9 + count * 2:11 + count * 2], 16)
            total = (count + (addr >> 8) + (addr & 0xFF) + rectype + sum(data)) & 0xFF
            assert ((~total) + 1) & 0xFF == checksum, f"bad checksum in record: {line!r}"
            if rectype == 0x01:
                saw_eof = True
                break
            assert rectype == 0x00, f"unsupported record type in: {line!r}"
            memory[addr:addr + count] = data
    assert saw_eof, "main.hex has no EOF (type 01) record"
    return memory


memory = load_intel_hex(sys.argv[1])

output = bytearray()


def read_port(port):
    if port & 0xFF == 0x01:  # MOD80_UART_STATUS: RXRDY and TXRDY both clear (ready)
        return 0x00
    return 0x00


def write_port(port, value):
    if port & 0xFF == 0x00:  # MOD80_UART_DATA
        output.append((~value) & 0xFF)


cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=read_port, write_port=write_port)
cpu.pc = 0x0100
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:  # "halt: jmp halt"
        break
else:
    raise SystemExit("simulator never reached the halt loop (step limit exceeded)")

assert bytes(output) == b"HELLO, WORLD!\r\n", output
print("PASS")
