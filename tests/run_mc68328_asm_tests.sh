#!/usr/bin/env bash
# Motorola MC68328 (DragonBall, 68EC000 core) instruction coverage through C `asm { }` blocks.
#
# tests/mc68328/asm/*.c: each file's asm block must assemble, and the --format=raw image must
# contain the bytes listed on its "// EXPECT_BYTES:" lines, contiguously and in order.
#
# tests/mc68328/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no
# output file.
#
# tests/mc68328/exec/*.c: each file is compiled --format=raw and run on qemu-system-m68k
# (-cpu m68000, the closest model to the MC68328's 68EC000 core; via tests/mc68328_qemu.py),
# starting from the image's own reset vectors, until its halt loop; D0 (the value main returns) must
# equal its "// EXPECT:" value.
#
# Usage: tests/run_mc68328_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v qemu-system-m68k >/dev/null 2>&1; then
    echo "qemu-system-m68k not found on PATH - install it (e.g. 'brew install qemu')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/mc68328/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=mc68328 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    words="$(grep -h '^// EXPECT_BYTES:' "$src" | sed 's#^// EXPECT_BYTES:##' | tr '\n' ' ')"
    if [ -z "$words" ]; then
        echo "FAIL asm/$name: no EXPECT_BYTES line"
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
        echo "PASS asm/$name ($result)"
        passed=$((passed + 1))
    else
        echo "FAIL asm/$name: $result"
        fail=1
    fi
done

for src in "$SCRIPT_DIR"/mc68328/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=mc68328 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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

for src in "$SCRIPT_DIR"/mc68328/exec/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/exec_$name.bin"
    want="$(grep -m1 -oE '^// EXPECT: *-?[0-9]+' "$src" | grep -oE '\-?[0-9]+$')"
    if ! "$RCC" --target=mc68328 --format=raw --out="$bin" "$src" >"$tmpdir/exec_$name.log" 2>&1; then
        echo "FAIL exec/$name: compile error"
        sed 's/^/    /' "$tmpdir/exec_$name.log"
        fail=1
        continue
    fi
    got="$(python3 -I "$SCRIPT_DIR/mc68328_qemu.py" "$bin" 2>&1)"
    if [ "$got" = "$want" ]; then
        echo "PASS exec/$name (d0=$got)"
        passed=$((passed + 1))
    else
        echo "FAIL exec/$name: expected $want, got $got"
        fail=1
    fi
done

echo "$passed passed"
exit $fail
