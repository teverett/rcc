#!/usr/bin/env bash
# STM8 instruction coverage through C `asm { }` blocks, plus separate compilation.
#
# tests/stm8/asm/*.c: each file's asm block must assemble, and the --format=raw image must contain
# the bytes listed on its "// EXPECT_BYTES:" lines, contiguously and in order.
#
# tests/stm8/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an error
# naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no output file.
#
# Linked programs (run from reset on ucsim's STM8 simulator, tests/stm8_sim.py, RAM pre-filled with
# 0xA5): globals defined, initialized and read across separately compiled objects, one of which
# has no `main`; an asm-level address-plus-offset reference into another object's array; and
# uninitialized globals that must read as zero on garbage-filled RAM. Too much RAM and a relative
# branch to another object must be link/assembly errors.
#
# (tests/stm8/*.c with an "// EXPECT:" line execute instructions on the simulator through
# tests/run_tests.sh --target=stm8.)
#
# Usage: tests/run_stm8_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"
case "$RCC" in /*) ;; *) RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")" ;; esac

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v ucsim_stm8 >/dev/null 2>&1 && ! command -v sstm8 >/dev/null 2>&1; then
    echo "ucsim_stm8/sstm8 (ucsim, part of sdcc) not found - install sdcc" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/stm8/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=stm8 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    bytes="$(grep -h '^// EXPECT_BYTES:' "$src" | sed 's#^// EXPECT_BYTES:##' | tr '\n' ' ')"
    if [ -z "$bytes" ]; then
        echo "FAIL asm/$name: no EXPECT_BYTES line"
        fail=1
        continue
    fi
    if result="$(python3 -I - "$bin" $bytes <<'PY'
import sys

data = open(sys.argv[1], "rb").read()
expected = bytes(int(b, 16) for b in sys.argv[2:])
at = data.find(expected)
if at < 0:
    print(f"expected {len(expected)} bytes not found in the {len(data)}-byte image")
    sys.exit(1)
print(f"{len(expected)} bytes at image offset {at:#x}")
PY
)"; then
        echo "PASS asm/$name ($result)"
        passed=$((passed + 1))
    else
        echo "FAIL asm/$name: $result"
        fail=1
    fi
done

for src in "$SCRIPT_DIR"/stm8/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=stm8 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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

run_sim() {
    python3 -I "$SCRIPT_DIR/stm8_sim.py" "$@"
}

# Compiles each named source to its own object in format $FMT and links them; the image lands in
# $tmpdir/$1.bin.
FMT=coff
link_program() {
    local prog="$1"
    shift
    local objs=()
    for c in "$@"; do
        "$RCC" --target=stm8 --format=$FMT --out="$tmpdir/$prog-$c.o" "$tmpdir/$c.c" >>"$tmpdir/$prog.log" 2>&1 || return 1
        objs+=("$tmpdir/$prog-$c.o")
    done
    "$RCC" --link --target=stm8 --format=raw --out="$tmpdir/$prog.bin" "${objs[@]}" >>"$tmpdir/$prog.log" 2>&1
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
    local x
    x="$(run_sim "$tmpdir/$prog.bin")"
    if [ "$x" = "$expect" ]; then
        echo "PASS link/$prog (x=$x)"
        passed=$((passed + 1))
    else
        echo "FAIL link/$prog: expected x=$expect, got '$x'"
        fail=1
    fi
}

# Globals defined (with and without initializers) in an object that has no main, including a
# `long`, a `char` and arrays; main's object multiplies a `long` across the call boundary.
cat >"$tmpdir/glob_lib.c" <<'EOF'
int counter = 40;
char tag = 3;
int table[4] = {5, 6, 7, 8};
long big = 100000;
int unset;
long unset_long;
int bump(int by) { counter = counter + by * 3; return counter; }
long lmul(long a, long b) { return a * b + unset_long; }
EOF
cat >"$tmpdir/glob_main.c" <<'EOF'
extern int counter;
extern char tag;
extern int table[4];
extern long big;
extern int unset;
int bump(int by);
long lmul(long a, long b);
int mine = 1000;
int main() {
    if (lmul(big, 3) != 300000) return -1;
    return bump(2) + tag + table[3] + unset + mine;
}
EOF
check_linked globals_across_objects 1057 glob_lib glob_main
FMT=elf check_linked globals_across_objects_elf 1057 glob_lib glob_main
FMT=aout check_linked globals_across_objects_aout 1057 glob_lib glob_main
check_linked globals_across_objects_reversed 1057 glob_main glob_lib

# An address-plus-offset reference into another object's array keeps its offset, both computed
# by C and written as `symbol+offset` in an asm block.
cat >"$tmpdir/addend_lib.c" <<'EOF'
int arr[6] = {10, 20, 30, 40, 50, 60};
EOF
cat >"$tmpdir/addend_main.c" <<'EOF'
extern int arr[6];
int viaasm;
int main() {
    int *p = &arr[4];
    asm {
        ldw x,g_arr+10
        ldw g_viaasm,x
    }
    return *p + arr[5] + viaasm;
}
EOF
check_linked addend_across_objects 170 addend_lib addend_main

# Uninitialized globals read as zero although RAM starts filled with 0xA5: the reset code clears
# all of RAM. Whole-program and linked.
cat >"$tmpdir/dirty.c" <<'EOF'
int a;
int b[3];
char c;
long long d;
int e = 0;
int main() { return a + b[0] + b[1] + b[2] + c + (int)d + (int)(d >> 32) + e + 7; }
EOF
if "$RCC" --target=stm8 --format=raw --out="$tmpdir/dirty.bin" "$tmpdir/dirty.c" >"$tmpdir/dirty.log" 2>&1; then
    x="$(run_sim "$tmpdir/dirty.bin" 0xA5)"
    if [ "$x" = "7" ]; then
        echo "PASS run/uninitialized_globals_zero_on_dirty_ram (x=$x)"
        passed=$((passed + 1))
    else
        echo "FAIL run/uninitialized_globals_zero_on_dirty_ram: expected x=7, got '$x'"
        fail=1
    fi
else
    echo "FAIL run/uninitialized_globals_zero_on_dirty_ram: compile error"
    sed 's/^/    /' "$tmpdir/dirty.log"
    fail=1
fi
cat >"$tmpdir/dirty_lib.c" <<'EOF'
int z[4];
long zl;
int zsum() { return z[0] + z[1] + z[2] + z[3] + (int)zl; }
EOF
cat >"$tmpdir/dirty_main.c" <<'EOF'
int zsum();
int y;
int main() { return zsum() + y + 9; }
EOF
check_linked uninitialized_globals_zero_on_dirty_ram 9 dirty_lib dirty_main

# Too many globals for the RAM below the frame stack is a link error, not an overlapping image.
cat >"$tmpdir/big_a.c" <<'EOF'
int big_a[1200];
int touch_a() { return big_a[0]; }
EOF
cat >"$tmpdir/big_b.c" <<'EOF'
int big_b[1000];
int touch_a();
int main() { return touch_a() + big_b[0]; }
EOF
if link_program ram_overflow big_a big_b; then
    echo "FAIL link/ram_overflow: a link needing more than 4KB of RAM succeeded"
    fail=1
elif grep -qF "bytes below the frame stack" "$tmpdir/ram_overflow.log" && [ ! -e "$tmpdir/ram_overflow.bin" ]; then
    echo "PASS link/ram_overflow"
    passed=$((passed + 1))
else
    echo "FAIL link/ram_overflow: expected the RAM-size error and no image, got:"
    sed 's/^/    /' "$tmpdir/ram_overflow.log"
    fail=1
fi

# A relative branch can't reach another object: it's an assembly error, not a silent bad offset.
cat >"$tmpdir/jr_main.c" <<'EOF'
int main() {
    asm {
        jra fn_elsewhere
    }
    return 0;
}
EOF
if "$RCC" --target=stm8 --format=coff --out="$tmpdir/jr_main.o" "$tmpdir/jr_main.c" >"$tmpdir/jr.log" 2>&1; then
    echo "FAIL link/relative_branch_across_objects: assembled"
    fail=1
elif grep -qF "line 3: asm { ... }: relative branch target 'fn_elsewhere' must be defined in this file" "$tmpdir/jr.log" &&
    [ ! -e "$tmpdir/jr_main.o" ]; then
    echo "PASS link/relative_branch_across_objects"
    passed=$((passed + 1))
else
    echo "FAIL link/relative_branch_across_objects: unexpected output:"
    sed 's/^/    /' "$tmpdir/jr.log"
    fail=1
fi

echo "$passed passed"
exit $fail
