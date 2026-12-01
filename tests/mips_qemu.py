"""Runs an r10000 --format=raw image on qemu-system-mips and returns a register.

The image is loaded at 0x80010000 on a big-endian `-M malta -cpu 4Kc` board, with a second
`loader` device setting the PC there directly, then polled through tests/qemu_wait.py until the
register dump settles into the program's halt loop. Returns the register (t0, where main's
result is left, by default) as a signed 32-bit int, or None if qemu never settled.

Usage as a script: mips_qemu.py IMAGE [--reg NAME]  (prints the register's value)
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
    with tempfile.TemporaryDirectory(prefix="mipsq") as tmp:
        monitor = os.path.join(tmp, "mon")
        qemu = subprocess.Popen(
            ["qemu-system-mips", "-M", "malta", "-cpu", "4Kc", "-m", "16M",
             "-device", f"loader,file={image},addr=0x80010000,cpu-num=0",
             "-device", "loader,addr=0x80010000,cpu-num=0",
             "-monitor", f"unix:{monitor},server,nowait", "-nographic", "-serial", "none",
             "-display", "none", "-no-reboot"],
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
    for name, value in re.findall(r"\b([a-z][a-z0-9]) ([0-9a-fA-F]{8})\b", result.stdout):
        regs.setdefault(name, int(value, 16))
    pc = re.search(r"pc=0x([0-9a-fA-F]+)", result.stdout)
    if pc:
        regs["pc"] = int(pc.group(1), 16)
    return regs


def to_signed(value):
    return value - 0x100000000 if value >= 0x80000000 else value


def run(image, reg="t0"):
    regs = registers(image)
    if regs is None or reg not in regs:
        return None
    return to_signed(regs[reg])


if __name__ == "__main__":
    args = sys.argv[1:]
    reg = "t0"
    if "--reg" in args:
        i = args.index("--reg")
        reg = args[i + 1].lower()
        del args[i:i + 2]
    value = run(args[0], reg)
    if value is None:
        sys.exit("qemu never settled into the halt loop")
    print(value)
