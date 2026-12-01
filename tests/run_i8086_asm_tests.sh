#!/usr/bin/env bash
# Intel 8086/80286 instruction coverage through C `asm { }` blocks.
#
# tests/i8086/asm/*.c: each file's asm block must assemble, and the --format=raw image must
# contain the bytes listed on its "// EXPECT_BYTES:" lines, contiguously and in order. A file
# marked "// TARGET: i286" is built for --target=i286 only; every other file is built for both
# --target=8086 and --target=i286 (the 80286 runs every 8086 instruction unchanged).
#
# tests/i8086/asm_errors/*.c: each file must fail to compile for its "// TARGET:" with a
# non-zero exit status, an error naming "line <EXPECT_ERROR_LINE>:" and containing the
# "// EXPECT_ERROR:" text, and no output file.
#
# tests/i8086/exec/*.c: each file is linked --format=raw and run under qemu-system-i386 by
# tests/qemu_8086_run.py; AX at the final `hlt` (the value main returns) must equal its
# "// EXPECT:" value. Built for --target=8086 unless marked "// TARGET: i286".
#
# Usage: tests/run_i8086_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "qemu-system-i386 not found on PATH - install it (e.g. 'brew install qemu')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

target_of() {
    grep -m1 '^// TARGET:' "$1" | sed 's#^// TARGET: *##'
}

for src in "$SCRIPT_DIR"/i8086/asm/*.c; do
    name="$(basename "$src" .c)"
    words="$(grep -h '^// EXPECT_BYTES:' "$src" | sed 's#^// EXPECT_BYTES:##' | tr '\n' ' ')"
    if [ -z "$words" ]; then
        echo "FAIL asm/$name: no EXPECT_BYTES line"
        fail=1
        continue
    fi
    targets="8086 i286"
    [ "$(target_of "$src")" = "i286" ] && targets="i286"
    for target in $targets; do
        bin="$tmpdir/$name.$target.bin"
        if ! "$RCC" --target="$target" --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
            echo "FAIL asm/$name ($target): compile error"
            sed 's/^/    /' "$tmpdir/$name.log"
            fail=1
            continue
        fi
        if result="$(python3 -I - "$bin" $words <<'PY'
import sys

data = open(sys.argv[1], "rb").read()
expected = bytes(int(b, 16) for b in sys.argv[2:])
at = data.find(expected)
if at < 0:
    print(f"expected {len(sys.argv) - 2} bytes not found in the {len(data)}-byte image")
    sys.exit(1)
print(f"{len(sys.argv) - 2} bytes at image offset {at:#x}")
PY
)"; then
            echo "PASS asm/$name ($target, $result)"
            passed=$((passed + 1))
        else
            echo "FAIL asm/$name ($target): $result"
            fail=1
        fi
    done
done

for src in "$SCRIPT_DIR"/i8086/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    target="$(target_of "$src")"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target="$target" --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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

for src in "$SCRIPT_DIR"/i8086/exec/*.c; do
    name="$(basename "$src" .c)"
    target="$(target_of "$src")"
    [ -z "$target" ] && target=8086
    bin="$tmpdir/exec_$name.bin"
    want="$(grep -m1 -oE '^// EXPECT: *-?[0-9]+' "$src" | grep -oE '\-?[0-9]+$')"
    if ! "$RCC" --target="$target" --format=raw --out="$bin" "$src" >"$tmpdir/exec_$name.log" 2>&1; then
        echo "FAIL exec/$name: compile error"
        sed 's/^/    /' "$tmpdir/exec_$name.log"
        fail=1
        continue
    fi
    if ! out="$(python3 -I "$SCRIPT_DIR/qemu_8086_run.py" "$bin" 2>&1)"; then
        echo "FAIL exec/$name: $out"
        fail=1
        continue
    fi
    eax="$(echo "$out" | grep -oE 'EAX=[0-9a-fA-F]+' | cut -d= -f2)"
    got=$((16#$eax & 0xFFFF))
    [ "$got" -ge 32768 ] && got=$((got - 65536))
    if [ "$got" = "$want" ]; then
        echo "PASS exec/$name ($target, ax=$got)"
        passed=$((passed + 1))
    else
        echo "FAIL exec/$name ($target): expected $want, got $got"
        fail=1
    fi
done

echo "$passed passed"
exit $fail
