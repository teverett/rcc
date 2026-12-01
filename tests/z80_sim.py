"""Runs an rcc --target=z80 --format=raw image on z80-python's Z80 core and prints HL.

The image loads at 0x8000 and runs from there until it reaches the entry sequence's halt loop
(`halt: jp halt`); HL then holds main's return value, printed as a signed 16-bit number. A
repeating block instruction (LDIR, CPIR, INIR, ...) also leaves PC unchanged while it repeats, so
the loop is recognized by its JP-to-itself opcode rather than by PC alone.

I/O ports, keyed on the low byte of the port address: reading port 0x20 returns 1, 2, 3, ... on
successive reads; writing port 0x21 adds the byte to a running 8-bit sum that reading port 0x21
returns; every other port reads back the last byte written to it (0 before any write).
"""

import sys

from z80_python import Z80CPU

BASE = 0x8000


def main(path):
    data = open(path, "rb").read()
    memory = bytearray(0x10000)
    memory[BASE:BASE + len(data)] = data
    ports = {}
    state = {"counter": 0, "sum": 0}

    def read_port(port):
        port &= 0xFF
        if port == 0x20:
            state["counter"] = (state["counter"] + 1) & 0xFF
            return state["counter"]
        if port == 0x21:
            return state["sum"]
        return ports.get(port, 0)

    def write_port(port, value):
        port &= 0xFF
        if port == 0x21:
            state["sum"] = (state["sum"] + value) & 0xFF
        ports[port] = value

    cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=read_port, write_port=write_port)
    cpu.pc = BASE
    for _ in range(5_000_000):
        pc = cpu.pc
        cpu.step()
        if cpu.pc == pc and memory[pc] == 0xC3 and (memory[(pc + 1) & 0xFFFF] | memory[(pc + 2) & 0xFFFF] << 8) == pc:
            break
    else:
        sys.exit("simulator never reached the halt loop")
    value = (cpu.h << 8) | cpu.l
    print(value - 0x10000 if value >= 0x8000 else value)


if __name__ == "__main__":
    main(sys.argv[1])
