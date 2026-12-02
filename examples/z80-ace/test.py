"""Verifies main.ace clears Display RAM and prints "HELLO, WORLD!" into it, run on a real,
independent Z80 core (z80-python).

main.ace is the real Jupiter Ace cassette "bytes file" layout (see
src/fileformat/ace/AceFormat.h's own header comment) - this script decodes it itself,
independently of rcc's own AceFormatReader, checking both chunks' own length prefixes and XOR
checksums against the format's own spec before trusting the bytes, the same "small from-spec
parser, not rcc's own reader" approach examples/8080-mod80/test.py takes with its own Intel HEX
file.

ace_cls()/ace_print() are both plain memory-mapped stores into Display RAM ($2400-$26FF) - no
port I/O at all - so this script doesn't need any read_port/write_port callback; it just loads
the decoded program at its own header-declared start address and inspects memory once the
simulator halts.

Usage: test.py MAINACE
"""
import sys

from z80_python import Z80CPU


def read_u16le(b, pos):
    return b[pos] | (b[pos + 1] << 8)


def load_ace(path):
    with open(path, "rb") as f:
        data = f.read()

    header_chunk_len = read_u16le(data, 0)
    assert header_chunk_len == 26, f"expected a 26-byte header chunk, got {header_chunk_len}"
    header = data[2:2 + 25]
    header_checksum = data[2 + 25]
    computed = 0
    for b in header:
        computed ^= b
    assert computed == header_checksum, "header checksum mismatch"

    file_type = header[0]
    assert file_type != 0, "expected a bytes file (non-zero file-type byte), got a dictionary save"
    file_length = read_u16le(header, 11)
    start_address = read_u16le(header, 13)

    data_chunk_start = 2 + header_chunk_len
    data_chunk_len = read_u16le(data, data_chunk_start)
    assert data_chunk_len == file_length + 1, "data chunk length disagrees with the header's file length"
    program = data[data_chunk_start + 2:data_chunk_start + 2 + file_length]
    data_checksum = data[data_chunk_start + 2 + file_length]
    computed = 0
    for b in program:
        computed ^= b
    assert computed == data_checksum, "data checksum mismatch"

    memory = bytearray(0x10000)
    memory[start_address:start_address + file_length] = program
    return memory, start_address


memory, start_address = load_ace(sys.argv[1])

cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=lambda port: 0xFF, write_port=lambda port, value: None)
cpu.pc = start_address
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:  # "halt: jp halt"
        break
else:
    raise SystemExit("simulator never reached the halt loop (step limit exceeded)")

display = bytes(memory[0x2400:0x2400 + 768])
expected = b"HELLO, WORLD!"
assert display[:len(expected)] == expected, display[:len(expected)]
assert display[len(expected):] == b" " * (768 - len(expected)), "expected the rest of Display RAM to stay spaces"
print("PASS")
