"""Runs a flat VAX binary on open-simh's `vax780` (a VAX-11/780, the full VAX instruction set).

The image is loaded at 0x4000 (VaxCodegen.cpp's kBaseAddress) with `load -o`, PC is set there,
and the program runs until HALT. Registers and memory longwords are then examined.
"""

import os
import subprocess
import sys
import tempfile

BASE = 0x4000


def run(image_path, examine, timeout=10):
    """Returns ({name: hex string}, console text), or (None, text) on a timeout.

    `examine` holds register names (r0-r11, ap, fp, sp, pc, psl) or hex memory addresses.
    """
    with tempfile.TemporaryDirectory() as tmp:
        script = os.path.join(tmp, "run.simh")
        lines = [f"load -o {image_path} {BASE:x}", f"d pc {BASE:x}", "go"]
        lines += [f"e {item}" for item in examine]
        lines.append("quit")
        with open(script, "w") as f:
            f.write("\n".join(lines) + "\n")
        try:
            out = subprocess.run(["vax780", script], stdin=subprocess.DEVNULL, capture_output=True, text=True,
                                 errors="replace", timeout=timeout).stdout
        except subprocess.TimeoutExpired:
            return None, ""
    values = {}
    for line in out.splitlines():
        if ":" not in line:
            continue
        name, _, rest = line.partition(":")
        parts = rest.split()
        if parts:
            values[name.strip().lower()] = parts[0]
    return values, out


if __name__ == "__main__":
    vals, text = run(os.path.abspath(sys.argv[1]), sys.argv[2:] or ["r0"])
    if vals is None:
        print("timed out")
        sys.exit(1)
    sys.stdout.write(text)
