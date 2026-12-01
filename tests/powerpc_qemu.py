"""Runs a powerpc --format=raw image on qemu-system-ppc and returns a register.

The image is loaded at 0x00100000 on qemu's bare `-M none -cpu G3` machine, with a second
`loader` device setting the PC there directly, then polled through tests/qemu_wait.py until the
register dump settles into the program's halt loop. Returns the register (r3, where main's
result is left, by default) as a signed 32-bit int, or None if qemu never settled.

Usage as a script: powerpc_qemu.py IMAGE [--reg NAME]  (prints the register's value; NAME is
rN, crN or xer)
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
    with tempfile.TemporaryDirectory(prefix="ppcq") as tmp:
        monitor = os.path.join(tmp, "mon")
        qemu = subprocess.Popen(
            ["qemu-system-ppc", "-M", "none", "-cpu", "G3", "-m", "16M",
             "-device", f"loader,file={image},addr=0x00100000,cpu-num=0",
             "-device", "loader,addr=0x00100000,cpu-num=0",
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
    for row, values in re.findall(r"^GPR(\d\d)((?:\s+[0-9a-fA-F]+)+)", result.stdout, re.M):
        for i, v in enumerate(values.split()):
            regs.setdefault(f"r{int(row) + i}", int(v, 16) & 0xFFFFFFFF)
    cr = re.search(r"^CR\s+([0-9a-fA-F]{8})", result.stdout, re.M)
    if cr:
        word = int(cr.group(1), 16)
        for i in range(8):
            regs[f"cr{i}"] = (word >> (28 - 4 * i)) & 0xF
    xer = re.search(r"XER\s+([0-9a-fA-F]+)", result.stdout)
    if xer:
        regs["xer"] = int(xer.group(1), 16) & 0xFFFFFFFF
    return regs


def to_signed(value):
    return value - 0x100000000 if value >= 0x80000000 else value


def run(image, reg="r3"):
    regs = registers(image)
    if regs is None or reg not in regs:
        return None
    return to_signed(regs[reg])


if __name__ == "__main__":
    args = sys.argv[1:]
    reg = "r3"
    if "--reg" in args:
        i = args.index("--reg")
        reg = args[i + 1].lower()
        del args[i:i + 2]
    value = run(args[0], reg)
    if value is None:
        sys.exit("qemu never settled into the halt loop")
    print(value)
