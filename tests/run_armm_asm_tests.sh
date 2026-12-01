#!/usr/bin/env bash
# ARMv7-M (cortex-m3) instruction coverage through C `asm { }` blocks.
#
# tests/armm/asm/*.c: each file's asm block must assemble, and the --format=raw image must
# contain the halfwords listed on its "// EXPECT_HALFWORDS:" lines, contiguously and in order.
#
# tests/armm/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no
# output file.
#
# Linked objects: two separately compiled COFF objects are linked into a raw image, whose entry
# sequence must set sp through r0 (MOVW/MOVT can't target sp); when qemu-system-arm is on PATH the
# image also runs on the mps2-an385 Cortex-M3 board and must return main's value in r0.
#
# Usage: tests/run_armm_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/armm/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=cortex-m3 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    halfwords="$(grep -h '^// EXPECT_HALFWORDS:' "$src" | sed 's#^// EXPECT_HALFWORDS:##' | tr '\n' ' ')"
    if [ -z "$halfwords" ]; then
        echo "FAIL asm/$name: no EXPECT_HALFWORDS line"
        fail=1
        continue
    fi
    if result="$(python3 -I - "$bin" $halfwords <<'PY'
import struct
import sys

data = open(sys.argv[1], "rb").read()
expected = b"".join(struct.pack("<H", int(h, 16)) for h in sys.argv[2:])
at = data.find(expected)
while at >= 0 and at % 2 != 0:
    at = data.find(expected, at + 1)
if at < 0:
    print(f"expected {len(sys.argv) - 2} halfwords not found in the {len(data)}-byte image")
    sys.exit(1)
print(f"{len(sys.argv) - 2} halfwords at image offset {at:#x}")
PY
)"; then
        echo "PASS asm/$name ($result)"
        passed=$((passed + 1))
    else
        echo "FAIL asm/$name: $result"
        fail=1
    fi
done

for src in "$SCRIPT_DIR"/armm/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=cortex-m3 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm_errors/$name: compiled successfully"
        fail=1
        continue
    fi
    if [ -e "$out" ]; then
        echo "FAIL asm_errors/$name: an output file was written despite the error"
        fail=1
        continue
    fi
    if ! grep -qF "line $line:" "$tmpdir/$name.log" || ! grep -qF "$want" "$tmpdir/$name.log"; then
        echo "FAIL asm_errors/$name: expected 'line $line:' and '$want' in:"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    echo "PASS asm_errors/$name"
    passed=$((passed + 1))
done

# --- linked objects ---
cat >"$tmpdir/link_main.c" <<'EOF'
int twice(int x);
int main() { return twice(21); }
EOF
cat >"$tmpdir/link_lib.c" <<'EOF'
int twice(int x) { return x + x; }
EOF
linked="$tmpdir/linked.bin"
if "$RCC" --target=cortex-m3 --format=coff --out="$tmpdir/link_main.o" "$tmpdir/link_main.c" >"$tmpdir/link.log" 2>&1 &&
    "$RCC" --target=cortex-m3 --format=coff --out="$tmpdir/link_lib.o" "$tmpdir/link_lib.c" >>"$tmpdir/link.log" 2>&1 &&
    "$RCC" --link --target=cortex-m3 --format=raw --out="$linked" "$tmpdir/link_main.o" "$tmpdir/link_lib.o" \
        >>"$tmpdir/link.log" 2>&1; then
    # movw r0,0 / movt r0,16 / mov sp,r0
    if python3 -I - "$linked" <<'PY'
import struct
import sys

data = open(sys.argv[1], "rb").read()
sys.exit(0 if data[:10] == struct.pack("<5H", 0xF240, 0x0000, 0xF2C0, 0x0010, 0x4685) else 1)
PY
    then
        echo "PASS link/entry_sets_sp_through_r0"
        passed=$((passed + 1))
    else
        echo "FAIL link/entry_sets_sp_through_r0: the linked image doesn't start with movw r0 / movt r0 / mov sp,r0"
        fail=1
    fi

    if command -v qemu-system-arm >/dev/null 2>&1; then
        # Cortex-M reads its initial SP/PC from a vector table at address 0; the linked image
        # loads at 0x1000 (kArmMBaseAddress), entered with the Thumb bit set.
        python3 -I - "$tmpdir/vec.bin" <<'PY'
import struct
import sys
open(sys.argv[1], "wb").write(struct.pack("<II", 0x20010000, 0x1000 | 1))
PY
        if r0="$(python3 -I - "$tmpdir" "$tmpdir/vec.bin" "$linked" <<'PY'
import os
import re
import socket
import subprocess
import sys
import time

tmp, vec, img = sys.argv[1:4]
sock = os.path.join(tmp, "mon.sock")
q = subprocess.Popen(["qemu-system-arm", "-M", "mps2-an385", "-device", f"loader,file={vec},addr=0x0",
                      "-device", f"loader,file={img},addr=0x1000", "-monitor", f"unix:{sock},server,nowait",
                      "-nographic", "-serial", "none", "-display", "none", "-no-reboot"],
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
try:
    for _ in range(100):
        if os.path.exists(sock):
            break
        time.sleep(0.05)
    time.sleep(1.0)
    s = socket.socket(socket.AF_UNIX)
    s.connect(sock)
    s.sendall(b"stop\ninfo registers\n")
    out = b""
    deadline = time.time() + 5
    s.settimeout(0.5)
    while time.time() < deadline and b"R00=" not in out:
        try:
            out += s.recv(65536)
        except socket.timeout:
            pass
    time.sleep(0.2)
    try:
        out += s.recv(65536)
    except socket.timeout:
        pass
    m = re.search(rb"R00=([0-9a-fA-F]+)", out)
    print(int(m.group(1), 16) if m else "none")
finally:
    q.kill()
PY
)" && [ "$r0" = "42" ]; then
            echo "PASS link/linked_image_runs (r0=$r0)"
            passed=$((passed + 1))
        else
            echo "FAIL link/linked_image_runs: expected r0=42, got '$r0'"
            fail=1
        fi
    else
        echo "SKIP link/linked_image_runs (qemu-system-arm not on PATH)"
    fi
else
    echo "FAIL link: compiling or linking the two-object program failed"
    sed 's/^/    /' "$tmpdir/link.log"
    fail=1
fi

echo "$passed passed"
exit $fail
