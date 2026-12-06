"""Runs a --target=8080 --format=raw image on a real Intel 8080 core (open-simh's `altair`
simulator, CPU set to 8080 with ITRAP, so an undefined opcode stops the run) and prints the
program's result: HL, as a signed 16-bit number, once execution reaches the entry sequence's
`halt: jmp halt` loop.

The image loads and starts at 0x0100. Both the whole-program entry sequence
(I8080Codegen.cpp's generate()) and the linker's (I8080LinkerFactory.cpp) are
`lxi sp; call fn_main; lhld ac; halt: jmp halt`, so the halt loop is always at 0x0109.

Usage: i8080_sim.py IMAGE [MAX_STEPS]
Exit status 0 with the result on stdout, or nonzero with the reason on stderr.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

BASE = 0x0100
HALT = BASE + 9


def run(image_path, max_steps=20_000_000):
    simh = shutil.which("altair")
    if simh is None:
        raise SystemExit("open-simh's 'altair' simulator not found on PATH (e.g. 'brew install open-simh')")
    data = open(image_path, "rb").read()
    if data[9:12] != bytes([0xC3, HALT & 0xFF, HALT >> 8]):
        raise SystemExit("image doesn't have the 'halt: jmp halt' loop at 0x%04x" % HALT)
    lines = ["set cpu 8080", "set cpu itrap"]
    lines += ["d %o %o" % (BASE + i, b) for i, b in enumerate(data)]
    lines += ["d pc %o" % BASE, "break %o" % HALT, "step %d" % max_steps, "ex pc", "ex hl", "exit"]
    fd, script = tempfile.mkstemp(suffix=".sim")
    try:
        with os.fdopen(fd, "w") as f:
            f.write("\n".join(lines) + "\n")
        out = subprocess.run([simh, script], capture_output=True, text=True, errors="replace",
                              timeout=300).stdout
    finally:
        os.unlink(script)
    pc = re.search(r"^PC:\s+([0-7]+)", out, re.M)
    hl = re.search(r"^HL:\s+([0-7]+)", out, re.M)
    if pc is None or hl is None:
        raise SystemExit("unexpected simulator output:\n" + out)
    if int(pc.group(1), 8) != HALT:
        raise SystemExit("stopped at pc=0x%04x, not the halt loop:\n%s" % (int(pc.group(1), 8), out))
    value = int(hl.group(1), 8)
    return value - 0x10000 if value >= 0x8000 else value


if __name__ == "__main__":
    steps = int(sys.argv[2]) if len(sys.argv) > 2 else 20_000_000
    print(run(sys.argv[1], steps))
