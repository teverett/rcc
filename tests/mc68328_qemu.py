"""Runs an mc68328 --format=raw image on qemu-system-m68k and returns D0.

qemu has no MC68328/DragonBall board, so the image runs on a bare `-M none -cpu m68000` machine,
the closest model to the MC68328's 68EC000 core; none of the programs touch the on-chip
peripherals. The image is loaded at address 0 and started by the CPU's own reset exception from
the image's vector table (initial SSP, then initial PC), as on the real chip, then polled through
tests/qemu_wait.py until the register dump settles into the program's halt loop. Returns D0 as a
signed 32-bit int, or None if qemu never settled.

Usage as a script: mc68328_qemu.py IMAGE [--reg NAME]  (prints the register's value)
"""

import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def registers(image, timeout=40):
    image = Path(image).resolve()
    with tempfile.TemporaryDirectory(prefix="mc68328q") as tmp:
        monitor = os.path.join(tmp, "mon")
        qemu = subprocess.Popen(
            ["qemu-system-m68k", "-M", "none", "-cpu", "m68000", "-m", "16M",
             "-device", f"loader,file={image},addr=0x0,cpu-num=0",
             "-monitor", f"unix:{monitor},server,nowait", "-display", "none", "-no-reboot"],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        )
        try:
            result = subprocess.run(
                [sys.executable, "-I", str(ROOT / "tests" / "qemu_wait.py"), monitor, str(timeout)],
                capture_output=True, text=True, timeout=timeout + 5,
            )
        finally:
            qemu.terminate()
            try:
                qemu.wait(timeout=5)
            except subprocess.TimeoutExpired:
                qemu.kill()
    if result.returncode != 0:
        return None
    regs = {}
    for name, value in re.findall(r"\b([DA][0-7]|PC|SR) = ([0-9a-fA-F]+)", result.stdout):
        regs.setdefault(name, int(value, 16))
    return regs


def to_signed(value):
    return value - 0x100000000 if value >= 0x80000000 else value


def run(image, reg="D0"):
    regs = registers(image)
    if regs is None or reg not in regs:
        return None
    return to_signed(regs[reg])


if __name__ == "__main__":
    args = sys.argv[1:]
    reg = "D0"
    if "--reg" in args:
        i = args.index("--reg")
        reg = args[i + 1].upper()
        del args[i:i + 2]
    value = run(args[0], reg)
    if value is None:
        sys.exit("qemu never settled into the halt loop")
    print(value)
