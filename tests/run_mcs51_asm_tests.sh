#!/usr/bin/env bash
# Intel MCS-51 instruction coverage through C `asm { }` blocks.
#
# tests/mcs51/asm/*.c: each file's asm block must assemble, and the --format=raw image must
# contain the bytes listed on its "// EXPECT_BYTES:" lines, contiguously and in order.
#
# tests/mcs51/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:", containing the "// EXPECT_ERROR:" text and the
# offending source text ("// EXPECT_ERROR_TEXT:"), and no output file.
#
# tests/mcs51/exec/*.c: each file is linked --format=raw and run on ucsim's 8051 simulator
# (`s51`, part of sdcc, via tests/mcs51_sim.py) until its halt loop; the value main returns must
# equal its "// EXPECT:" value.
#
# Usage: tests/run_mcs51_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v s51 >/dev/null 2>&1; then
    echo "s51 (ucsim, part of sdcc) not found - install sdcc" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/mcs51/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=8051 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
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

for src in "$SCRIPT_DIR"/mcs51/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    text="$(grep -m1 '^// EXPECT_ERROR_TEXT:' "$src" | sed 's#^// EXPECT_ERROR_TEXT: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=8051 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm_errors/$name: compiled successfully"
        fail=1
        continue
    fi
    if [ -e "$out" ]; then
        echo "FAIL asm_errors/$name: an output file was written despite the error"
        fail=1
        continue
    fi
    if ! grep -qF "line $line:" "$tmpdir/$name.log" || ! grep -qF "$want" "$tmpdir/$name.log" ||
            ! grep -qF "$text" "$tmpdir/$name.log"; then
        echo "FAIL asm_errors/$name: expected 'line $line:', '$want' and \"$text\" in:"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    echo "PASS asm_errors/$name"
    passed=$((passed + 1))
done

for src in "$SCRIPT_DIR"/mcs51/exec/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/exec_$name.bin"
    want="$(grep -m1 -oE '^// EXPECT: *-?[0-9]+' "$src" | grep -oE '\-?[0-9]+$')"
    if ! "$RCC" --target=8051 --format=raw --out="$bin" "$src" >"$tmpdir/exec_$name.log" 2>&1; then
        echo "FAIL exec/$name: compile error"
        sed 's/^/    /' "$tmpdir/exec_$name.log"
        fail=1
        continue
    fi
    got="$(python3 "$SCRIPT_DIR/mcs51_sim.py" "$bin" 2>&1)"
    if [ "$got" = "$want" ]; then
        echo "PASS exec/$name (s51, result=$got)"
        passed=$((passed + 1))
    else
        echo "FAIL exec/$name: expected $want, got $got"
        fail=1
    fi
done

echo "$passed passed"
exit $fail
