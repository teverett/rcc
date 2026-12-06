"""Runs an MCS-51 raw image on ucsim's real 8051 simulator (`s51`, shipped with sdcc).

The image is loaded at CODE address 0 and run until it reaches its halt loop (the first
`LJMP` to its own address); the program's 16-bit result is then read out of the `_ac`
pseudo-register at internal RAM 0x30/0x31 (MCS51Assembler.h's kMCS51PseudoRegisterEquates).

Usage: python3 tests/mcs51_sim.py image.bin [cpu [fill]]
    cpu: 8051 (default), 8052, 8031 or 8032; fill: a byte every RAM location starts as
Prints the signed result, or TIMEOUT if the program never reaches its halt loop.
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile


def halt_address(data):
    for i in range(len(data) - 2):
        if data[i] == 0x02 and (data[i + 1] << 8 | data[i + 2]) == i:
            return i
    return None


def to_ihx(data):
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        rec = [len(chunk), i >> 8, i & 0xFF, 0] + list(chunk)
        lines.append(":" + "".join("%02X" % b for b in rec) + "%02X" % ((-sum(rec)) & 0xFF))
    lines.append(":00000001FF")
    return "\n".join(lines) + "\n"


def available():
    return shutil.which("s51") is not None


def run(data, cpu="8051", timeout=60, dump=None, fill=None):
    """Returns the signed `_ac` result, or None if the halt loop isn't reached.

    `dump` optionally names (memory, start, length) to read back instead, returning its bytes.
    `fill` sets every internal and external RAM byte to that value before the run; otherwise
    they start with ucsim's own power-on contents.
    """
    halt = halt_address(data)
    if halt is None:
        return None
    with tempfile.TemporaryDirectory() as td:
        ihx = os.path.join(td, "image.ihx")
        with open(ihx, "w") as f:
            f.write(to_ihx(data))
        mem, start, length = dump or ("iram", 0x30, 2)
        prefill = "" if fill is None else f"fill iram 0 0xff {fill}\nfill xram 0 0xffff {fill}\n"
        commands = prefill + f"break 0x{halt:x}\nrun\ndump {mem} 0x{start:x} 0x{start + length - 1:x}\nquit\n"
        try:
            proc = subprocess.run(["s51", "-q", "-t", cpu, ihx], input=commands, capture_output=True,
                                  text=True, errors="replace", timeout=timeout)
        except subprocess.TimeoutExpired:
            return None
    out = proc.stdout
    if "Breakpoint" not in out:
        return None
    tail = out[out.rindex("Breakpoint"):]
    values = []
    for row in re.finditer(r"^0x[0-9a-f]+ {2,}(.*)$", tail, re.M):
        tokens = row.group(1).split()
        values.extend(int(b, 16) for b in tokens[:min(8, length - len(values))])
        if len(values) >= length:
            break
    if dump:
        return bytes(values)
    value = values[0] | values[1] << 8
    return value - 0x10000 if value >= 0x8000 else value


if __name__ == "__main__":
    with open(sys.argv[1], "rb") as f:
        image = f.read()
    result = run(image, sys.argv[2] if len(sys.argv) > 2 else "8051",
                 fill=int(sys.argv[3], 0) if len(sys.argv) > 3 else None)
    print("TIMEOUT" if result is None else result)
