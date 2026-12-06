"""Runs a pdp10 `--format=raw` image on open-simh's `pdp10` simulator (a KS10).

The image (5 bytes per 36-bit word, loaded at 010000) is re-encoded as a RIM10B paper-tape
block for `load -r`, which also sets the start PC; the simulator's `d`/`e` commands on memory
addresses crash, so only accumulators are read back.

    python3 tests/pdp10_rim10.py image.bin [AC ...]   prints "ACn: octal" lines
"""
import os
import subprocess
import sys
import tempfile

FMASK = 0o777777777777
RMASK = 0o777777
BASE = 0o10000  # Pdp10Codegen.cpp's kBaseAddress


def words_of(data):
    if len(data) % 5:
        raise ValueError(f"raw image length {len(data)} isn't a multiple of 5 bytes/word")
    out = []
    for i in range(0, len(data), 5):
        b0, b1, b2, b3, b4 = data[i:i + 5]
        out.append((b0 & 0xF) << 32 | b1 << 24 | b2 << 16 | b3 << 8 | b4)
    return out


def rim10(words):
    out = bytearray()

    def enc(w):
        w &= FMASK
        for i in range(6):
            out.append(((w >> (30 - 6 * i)) & 0x3F) | 0x80)

    loader_words = 0o16
    enc(((RMASK ^ (loader_words - 1)) & RMASK) << 18)
    for _ in range(loader_words):
        enc(0)
    header = (((-len(words)) & RMASK) << 18) | ((BASE - 1) & RMASK)
    enc(header)
    checksum = header
    for w in words:
        enc(w)
        checksum = (checksum + w) & FMASK
    enc(checksum)
    enc((0o254 << 27) | BASE)
    return bytes(out)


def run(image_path, regs, timeout=10):
    """Boots the image and returns {"AC1": int, ...} for the requested registers (None on failure)."""
    with open(image_path, "rb") as f:
        words = words_of(f.read())
    with tempfile.TemporaryDirectory() as tmp:
        tape = os.path.join(tmp, "prog.rim")
        script = os.path.join(tmp, "prog.simh")
        with open(tape, "wb") as f:
            f.write(rim10(words))
        with open(script, "w") as f:
            f.write(f"load -r {tape}\ngo\n")
            for r in regs:
                f.write(f"e {r}\n")
            f.write("quit\n")
        try:
            result = subprocess.run(["pdp10", script], stdin=subprocess.DEVNULL, capture_output=True,
                                    text=True, errors="replace", timeout=timeout)
        except subprocess.TimeoutExpired:
            return None
    values = {}
    for line in result.stdout.splitlines():
        name, _, rest = line.partition(":")
        if name.upper() in (r.upper() for r in regs) and rest.split():
            values[name.upper()] = int(rest.split()[0], 8)
    return values


if __name__ == "__main__":
    got = run(sys.argv[1], sys.argv[2:] or ["AC1"])
    if got is None:
        print("timed out")
        sys.exit(1)
    for name, value in got.items():
        print(f"{name}: {value:012o}")
