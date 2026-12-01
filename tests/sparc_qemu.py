"""Runs a sparc --format=raw image on qemu-system-sparc and returns a register.

The image is loaded at 0x00004000 on qemu's bare `-M none` machine (RAM from address 0) with a
Fujitsu MB86904 (SPARC V8) CPU, and a second `loader` device sets the PC there directly. The CPU
leaves reset with its MMU off in boot mode, where instruction fetches below 512 KB and every data
access go straight to that RAM. The machine is polled through tests/qemu_wait.py until the
register dump settles into the program's halt loop. Returns the register (%o0, where main's
result is left, by default) as a signed 32-bit int, or None if qemu never settled.

Usage as a script: sparc_qemu.py IMAGE [--reg NAME]  (prints the register's value; NAME is
%g0-%g7, %o0-%o7, %l0-%l7, %i0-%i7 with or without the '%', or y, psr, wim, fsr)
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
    with tempfile.TemporaryDirectory(prefix="sparcq") as tmp:
        monitor = os.path.join(tmp, "mon")
        qemu = subprocess.Popen(
            ["qemu-system-sparc", "-M", "none", "-cpu", "Fujitsu-MB86904", "-m", "16M",
             "-device", f"loader,file={image},addr=0x00004000,cpu-num=0",
             "-device", "loader,addr=0x00004000,cpu-num=0",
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
    for bank, values in re.findall(r"%([goli])0-7:((?:\s+[0-9a-fA-F]{8}){8})", result.stdout):
        for i, v in enumerate(values.split()):
            regs.setdefault(f"{bank}{i}", int(v, 16))
    for name in ("psr", "wim", "fsr", "y", "pc", "npc"):
        m = re.search(rf"\b{name}: ([0-9a-fA-F]{{8}})", result.stdout)
        if m:
            regs.setdefault(name, int(m.group(1), 16))
    return regs


def to_signed(value):
    return value - 0x100000000 if value >= 0x80000000 else value


def run(image, reg="o0"):
    regs = registers(image)
    reg = reg.lower().lstrip("%")
    if regs is None or reg not in regs:
        return None
    return to_signed(regs[reg])


if __name__ == "__main__":
    args = sys.argv[1:]
    reg = "o0"
    if "--reg" in args:
        i = args.index("--reg")
        reg = args[i + 1]
        del args[i:i + 2]
    value = run(args[0], reg)
    if value is None:
        sys.exit("qemu never settled into the halt loop")
    print(value)
