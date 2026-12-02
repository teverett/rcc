"""Verifies main.com prints "HELLO, WORLD!\r\n" through CP/M BDOS console output, run on a real,
independent Z80 core (z80-python).

main.com is a plain CP/M `.com` image (see Z80LinkerFactory.cpp's makeZ80EinsteinLinker()): no
header, loaded at $0100 and entered there directly, exactly like a real Xtal DOS would. There's no
BDOS code in this image for `call 5` (address 5) to actually reach, so this harness intercepts it
itself: whenever PC reaches 5 (right after the `call 5` that pushed a return address), it reads
the requested BDOS function out of register C the same way a real BDOS would, emulates the two
console-output functions einstein.c's `einstein_putc()`/`einstein_print()` can reach (2: output the
character in E; 9: output the '$'-terminated string at DE) into an in-memory buffer instead of a
real console, then pops the return address itself and sets PC there - standing in for the `ret`
a real BDOS routine would execute, since no real BDOS is mapped in to execute one.

The program's own exit is `jp 0` (CP/M's warm-boot vector - see makeZ80EinsteinLinker()'s own
comment for why this isn't `ret`/`halt`), so the harness stops as soon as PC reaches 0.

Usage: test.py MAINCOM
"""
import sys

from z80_python import Z80CPU

BASE = 0x100


def main(path):
    with open(path, "rb") as f:
        data = f.read()

    memory = bytearray(0x10000)
    memory[BASE:BASE + len(data)] = data

    cpu = Z80CPU(memory.__getitem__, memory.__setitem__)
    cpu.pc = BASE
    cpu.sp = 0xFF00

    output = bytearray()

    for _ in range(2_000_000):
        if cpu.pc == 0:
            break
        if cpu.pc == 5:
            func = cpu.c
            if func == 2:
                output.append(cpu.e)
            elif func == 9:
                addr = (cpu.d << 8) | cpu.e
                while memory[addr] != ord('$'):
                    output.append(memory[addr])
                    addr = (addr + 1) & 0xFFFF
            ret_lo = memory[cpu.sp]
            ret_hi = memory[(cpu.sp + 1) & 0xFFFF]
            cpu.sp = (cpu.sp + 2) & 0xFFFF
            cpu.pc = (ret_hi << 8) | ret_lo
            continue
        cpu.step()
    else:
        raise SystemExit("simulator never reached the warm-boot (jp 0) exit (step limit exceeded)")

    assert bytes(output) == b"HELLO, WORLD!\r\n", output
    print("PASS")


if __name__ == "__main__":
    main(sys.argv[1])
