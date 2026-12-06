"""Runs a flat PDP-11 binary on open-simh's `pdp11` (a PDP-11/70 with FP11 floating point).

open-simh's PDP-11 `load` command expects an absolute-loader paper tape, not a flat image, so the
image is deposited one word at a time (`d <addr> <word>`, octal) at 010000, PC is set there, and
the program runs until HALT. Registers and memory words are then examined.
"""

import os
import subprocess
import sys
import tempfile

BASE = 0o10000


def _script(image, examine, simh_commands):
    if len(image) % 2:
        image += b"\x00"
    lines = ["set cpu 11/70"] + list(simh_commands)
    for i in range(0, len(image), 2):
        lines.append(f"d {BASE + i:o} {image[i] | (image[i + 1] << 8):o}")
    lines.append(f"d pc {BASE:o}")
    lines.append("go")
    for item in examine:
        lines.append(f"e {item}")
    lines.append("quit")
    return "\n".join(lines) + "\n"


def run(image_path, examine, simh_commands=(), timeout=10):
    """Returns ({name: octal string}, console text), or (None, text) on a timeout.

    `examine` holds register names (r0, pc, psw, fpp's fps) or octal memory addresses.
    """
    with open(image_path, "rb") as f:
        image = f.read()
    with tempfile.TemporaryDirectory() as tmp:
        script = os.path.join(tmp, "run.simh")
        with open(script, "w") as f:
            f.write(_script(image, examine, simh_commands))
        try:
            out = subprocess.run(["pdp11", script], stdin=subprocess.DEVNULL, capture_output=True,
                                 text=True, errors="replace", timeout=timeout).stdout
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
    vals, text = run(sys.argv[1], sys.argv[2:] or ["r0"])
    if vals is None:
        print("timed out")
        sys.exit(1)
    sys.stdout.write(text)
