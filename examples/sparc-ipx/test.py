"""Verifies main.raw returns 94 under qemu-system-sparc, via tests/sparc_qemu.py - see that
script's own header comment for how it runs a bare `--format=raw` sparc image and reads a
register back out of the settled machine.

Usage: test.py BINFILE
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests"))
import sparc_qemu  # noqa: E402

o0 = sparc_qemu.run(sys.argv[1])
assert o0 is not None, "qemu never settled"
assert o0 == 94, o0
print("PASS (o0=94)")
