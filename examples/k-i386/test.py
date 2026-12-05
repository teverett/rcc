"""Verifies main.bin returns 43 under a real qemu-system-i386, the same way
tests/run_tests.sh's own check_i386_impl() does: '-kernel main.bin' boots the
Multiboot raw image directly into 32-bit protected mode (no BIOS/boot sector
of this program's own involved at all - see i386's own --format=raw), then
tests/qemu_wait.py polls a monitor connection until the register dump
settles into the linker's own halt loop, reading main()'s return value back
out of EAX.

Usage: test.py BINFILE
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
binfile = Path(sys.argv[1]).resolve()
monitor = binfile.with_name("qemu.monitor")
monitor.unlink(missing_ok=True)

qemu = subprocess.Popen([
    "qemu-system-i386", "-kernel", str(binfile),
    "-monitor", f"unix:{monitor},server,nowait", "-display", "none", "-no-reboot",
])
try:
    result = subprocess.run(
        [sys.executable, "-I", str(ROOT / "tests" / "qemu_wait.py"), str(monitor), "40"],
        capture_output=True, text=True, timeout=45,
    )
finally:
    qemu.terminate()
    try:
        qemu.wait(timeout=5)
    except subprocess.TimeoutExpired:
        qemu.kill()

if result.returncode != 0:
    sys.exit(f"qemu_wait failed:\n{result.stdout}\n{result.stderr}")

match = re.search(r"EAX=([0-9a-fA-F]+)", result.stdout)
assert match, result.stdout
eax = int(match.group(1), 16)
if eax >= 0x80000000:
    eax -= 0x100000000
assert eax == 43, eax
print("PASS (EAX=43)")
