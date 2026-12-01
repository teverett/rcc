#!/usr/bin/env bash
# STM32 (Cortex-M3) instruction coverage through C `asm { }` blocks, plus separate compilation.
#
# tests/stm32/asm/*.c: each file's asm block must assemble, and the --format=raw image must
# contain the halfwords listed on its "// EXPECT_HALFWORDS:" lines, contiguously and in order.
#
# tests/stm32/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no
# output file.
#
# Linked objects (run on qemu's stm32vldiscovery board when qemu-system-arm is on PATH, else only
# linked): globals defined, initialized and read across separately compiled COFF objects, one of
# which has no `main`; an address-plus-offset reference to another object's array; and a program
# run with SRAM pre-filled with garbage, whose uninitialized globals must still read as zero.
#
# Usage: tests/run_stm32_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"
case "$RCC" in /*) ;; *) RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")" ;; esac

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/stm32/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=stm32 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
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

for src in "$SCRIPT_DIR"/stm32/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=stm32 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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

# Runs a raw image on stm32vldiscovery and prints r0 (signed) once it settles in its halt loop.
# Extra arguments are passed to qemu (e.g. a loader device that pre-fills SRAM).
run_qemu() {
    python3 -I - "$tmpdir" "$@" <<'PY'
import os
import re
import socket
import subprocess
import sys
import time

tmp, img = sys.argv[1], sys.argv[2]
extra = sys.argv[3:]
sock = os.path.join(tmp, "mon.sock")
if os.path.exists(sock):
    os.unlink(sock)
q = subprocess.Popen(["qemu-system-arm", "-M", "stm32vldiscovery", "-kernel", img, *extra,
                      "-monitor", f"unix:{sock},server,nowait", "-display", "none", "-serial", "none",
                      "-no-reboot"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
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
    m = re.search(rb"R00=([0-9a-fA-F]+)", out)
    if m:
        v = int(m.group(1), 16)
        print(v - (1 << 32) if v >= 1 << 31 else v)
    else:
        print("none")
finally:
    q.kill()
PY
}

# Compiles each named source to its own COFF object and links them; the image lands in $tmpdir/$1.bin.
link_program() {
    local prog="$1"
    shift
    local objs=()
    for c in "$@"; do
        "$RCC" --target=stm32 --format=coff --out="$tmpdir/$prog-$c.o" "$tmpdir/$c.c" >>"$tmpdir/$prog.log" 2>&1 || return 1
        objs+=("$tmpdir/$prog-$c.o")
    done
    "$RCC" --link --target=stm32 --format=raw --out="$tmpdir/$prog.bin" "${objs[@]}" >>"$tmpdir/$prog.log" 2>&1
}

check_linked() {
    local prog="$1" expect="$2"
    shift 2
    if ! link_program "$prog" "$@"; then
        echo "FAIL link/$prog: compiling or linking failed"
        sed 's/^/    /' "$tmpdir/$prog.log"
        fail=1
        return
    fi
    if ! command -v qemu-system-arm >/dev/null 2>&1; then
        echo "SKIP link/$prog run (qemu-system-arm not on PATH; linked only)"
        passed=$((passed + 1))
        return
    fi
    local r0
    r0="$(run_qemu "$tmpdir/$prog.bin")"
    if [ "$r0" = "$expect" ]; then
        echo "PASS link/$prog (r0=$r0)"
        passed=$((passed + 1))
    else
        echo "FAIL link/$prog: expected r0=$expect, got '$r0'"
        fail=1
    fi
}

# Globals defined (with and without initializers) in an object that has no main.
cat >"$tmpdir/glob_lib.c" <<'EOF'
int counter = 40;
char tag = 3;
int table[4] = {5, 6, 7, 8};
int unset;
int bump(int by) { counter = counter + by; return counter; }
EOF
cat >"$tmpdir/glob_main.c" <<'EOF'
extern int counter;
extern char tag;
extern int table[4];
extern int unset;
int bump(int by);
int mine = 1000;
int main() { return bump(2) + tag + table[3] + unset + mine; }
EOF
check_linked globals_across_objects 1053 glob_lib glob_main

# Each object's RAM is placed after the previous one's, word-aligned, even after an odd-sized one.
cat >"$tmpdir/odd_a.c" <<'EOF'
char odd[3] = {1, 2, 3};
int sum_odd() { return odd[0] + odd[1] + odd[2]; }
EOF
cat >"$tmpdir/odd_b.c" <<'EOF'
int word = 0x11223344;
short half = -2;
int sum_odd();
int main() { if (((int)&word & 3) != 0) return -1; return sum_odd() + (word == 0x11223344) + half; }
EOF
check_linked odd_sized_globals 5 odd_a odd_b

# An address-plus-offset reference into another object's array keeps its offset.
cat >"$tmpdir/addend_lib.c" <<'EOF'
int arr[6] = {10, 20, 30, 40, 50, 60};
EOF
cat >"$tmpdir/addend_main.c" <<'EOF'
extern int arr[6];
int main() { int *p = &arr[4]; return *p + arr[5]; }
EOF
check_linked addend_across_objects 110 addend_lib addend_main

# SRAM pre-filled with 0xA5 before reset: the reset handler's clear still leaves every
# uninitialized global (and a zero-initialized one) reading as zero.
cat >"$tmpdir/dirty.c" <<'EOF'
int a;
int b[3];
char c;
long long d;
int e = 0;
int main() { return a + b[0] + b[1] + b[2] + c + (int)d + (int)(d >> 32) + e + 7; }
EOF
if "$RCC" --target=stm32 --format=raw --out="$tmpdir/dirty.bin" "$tmpdir/dirty.c" >"$tmpdir/dirty.log" 2>&1; then
    python3 -I -c 'import sys; open(sys.argv[1], "wb").write(b"\xa5" * 8192)' "$tmpdir/fill.bin"
    if command -v qemu-system-arm >/dev/null 2>&1; then
        r0="$(run_qemu "$tmpdir/dirty.bin" -device "loader,file=$tmpdir/fill.bin,addr=0x20000000")"
        if [ "$r0" = "7" ]; then
            echo "PASS run/uninitialized_globals_zero_on_dirty_ram (r0=$r0)"
            passed=$((passed + 1))
        else
            echo "FAIL run/uninitialized_globals_zero_on_dirty_ram: expected r0=7, got '$r0'"
            fail=1
        fi
    else
        echo "SKIP run/uninitialized_globals_zero_on_dirty_ram (qemu-system-arm not on PATH)"
    fi
else
    echo "FAIL run/uninitialized_globals_zero_on_dirty_ram: compile error"
    sed 's/^/    /' "$tmpdir/dirty.log"
    fail=1
fi

# The same, under separate compilation (the linker's entry sequence clears SRAM).
cat >"$tmpdir/dirty_lib.c" <<'EOF'
int z[4];
int zsum() { return z[0] + z[1] + z[2] + z[3]; }
EOF
cat >"$tmpdir/dirty_main.c" <<'EOF'
int zsum();
int y;
int main() { return zsum() + y + 9; }
EOF
if link_program dirty_linked dirty_lib dirty_main && command -v qemu-system-arm >/dev/null 2>&1; then
    r0="$(run_qemu "$tmpdir/dirty_linked.bin" -device "loader,file=$tmpdir/fill.bin,addr=0x20000000")"
    if [ "$r0" = "9" ]; then
        echo "PASS link/uninitialized_globals_zero_on_dirty_ram (r0=$r0)"
        passed=$((passed + 1))
    else
        echo "FAIL link/uninitialized_globals_zero_on_dirty_ram: expected r0=9, got '$r0'"
        fail=1
    fi
elif [ -e "$tmpdir/dirty_linked.bin" ]; then
    echo "SKIP link/uninitialized_globals_zero_on_dirty_ram (qemu-system-arm not on PATH)"
else
    echo "FAIL link/uninitialized_globals_zero_on_dirty_ram: compiling or linking failed"
    sed 's/^/    /' "$tmpdir/dirty_linked.log"
    fail=1
fi

# Too many globals for the 8KB SRAM must be a link error, not a silently overlapping image.
cat >"$tmpdir/big_a.c" <<'EOF'
int big_a[1500];
int touch_a() { return big_a[0]; }
EOF
cat >"$tmpdir/big_b.c" <<'EOF'
int big_b[1000];
int touch_a();
int main() { return touch_a() + big_b[0]; }
EOF
if link_program ram_overflow big_a big_b; then
    echo "FAIL link/ram_overflow: a link needing more than 8KB of SRAM succeeded"
    fail=1
elif grep -qF "more than the STM32F100RB's 8192-byte SRAM" "$tmpdir/ram_overflow.log" && [ ! -e "$tmpdir/ram_overflow.bin" ]; then
    echo "PASS link/ram_overflow"
    passed=$((passed + 1))
else
    echo "FAIL link/ram_overflow: expected the SRAM-size error and no image, got:"
    sed 's/^/    /' "$tmpdir/ram_overflow.log"
    fail=1
fi

echo "$passed passed"
exit $fail
