"""Runs an STM8 flash image on ucsim's STM8 simulator (`ucsim_stm8`, or `sstm8` in older sdcc
releases, shipped with sdcc).

The image is loaded at 0x8000 (the STM8S208's flash, where its reset vector lives) and run from
reset until it reaches the halt loop (`call fn_main; ldw x,ac; jra .` at the end of the startup
sequence). Before reset every RAM byte is filled with `fill` (0xA5 unless given), so a program
that reads RAM it never wrote sees garbage rather than a convenient zero. The result is the `x`
register at the halt loop, which holds main's return value.

Usage: python3 tests/stm8_sim.py image.bin [fill]
Prints the signed 16-bit result, or TIMEOUT if the program never reaches its halt loop.
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile

BASE = 0x8000
RAM_END = 0x1800


def halt_address(data):
    # call fn_main (CD hh ll) ; ldw x,ac (CE hh ll) ; jra . (20 FE)
    for i in range(0x80, len(data) - 8):
        if data[i] == 0xCD and data[i + 3] == 0xCE and data[i + 6] == 0x20 and data[i + 7] == 0xFE:
            return BASE + i + 6
    return None


def to_ihx(data, base):
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        addr = base + i
        rec = [len(chunk), (addr >> 8) & 0xFF, addr & 0xFF, 0] + list(chunk)
        lines.append(":" + "".join("%02X" % b for b in rec) + "%02X" % ((-sum(rec)) & 0xFF))
    lines.append(":00000001FF")
    return "\n".join(lines) + "\n"


def simulator():
    return shutil.which("ucsim_stm8") or shutil.which("sstm8")


def available():
    return simulator() is not None


def run(data, fill=0xA5, timeout=60, dump=None):
    """Returns the signed `x` at the halt loop, or None if it is never reached.

    `dump` optionally names (start, length) of RAM to read back instead, returning its bytes.
    """
    halt = halt_address(data)
    if halt is None:
        return None
    with tempfile.TemporaryDirectory() as td:
        ihx = os.path.join(td, "image.ihx")
        with open(ihx, "w") as f:
            f.write(to_ihx(data, BASE))
        commands = f"fill rom 0 0x{RAM_END - 1:x} {fill}\nreset\nbreak 0x{halt:x}\nrun\ninfo registers\n"
        if dump:
            start, length = dump
            commands += f"dump /h rom 0x{start:x} 0x{start + length - 1:x}\n"
        commands += "quit\n"
        try:
            proc = subprocess.run([simulator(), "-q", ihx], input=commands, capture_output=True, text=True,
                                  errors="replace", timeout=timeout)
        except subprocess.TimeoutExpired:
            return None
    out = proc.stdout
    if "Breakpoint" not in out:
        return None
    tail = out[out.rindex("Breakpoint"):]
    if dump:
        values = []
        for row in re.finditer(r"^0x[0-9a-f]+((?: [0-9a-f]{2})+)", tail, re.M):
            values.extend(int(b, 16) for b in row.group(1).split())
        return bytes(values[:dump[1]])
    m = re.search(r"X= 0x([0-9a-f]{4})", tail)
    if not m:
        return None
    value = int(m.group(1), 16)
    return value - 0x10000 if value >= 0x8000 else value


if __name__ == "__main__":
    with open(sys.argv[1], "rb") as f:
        image = f.read()
    result = run(image, int(sys.argv[2], 0) if len(sys.argv) > 2 else 0xA5)
    print("TIMEOUT" if result is None else result)
