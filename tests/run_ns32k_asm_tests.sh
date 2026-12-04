#!/usr/bin/env bash
# NS32000 instruction coverage through C `asm { }` blocks.
#
# tests/ns32k/asm/*.c: each file must compile to --format=raw (--target=ns32k), and every
# "// EXPECT_BYTES:" line is a run of hex bytes that must appear contiguously in the image. No
# verified NS32000 emulator exists for this project (see docs/known-bugs.md), so the images are
# checked byte for byte but never executed.
#
# tests/ns32k/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no
# output file.
#
# Usage: tests/run_ns32k_asm_tests.sh [path/to/rcc]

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

for src in "$SCRIPT_DIR"/ns32k/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=ns32k --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    if ! grep -q '^// EXPECT_BYTES:' "$src"; then
        echo "FAIL asm/$name: no EXPECT_BYTES line"
        fail=1
        continue
    fi
    if ! result="$(python3 -I - "$bin" "$src" <<'PY'
import sys
image = open(sys.argv[1], "rb").read()
runs = [bytes.fromhex(line.split(":", 1)[1]) for line in open(sys.argv[2]) if line.startswith("// EXPECT_BYTES:")]
total = 0
for want in runs:
    if want not in image:
        print("bytes " + want.hex(" ") + " not found in the image")
        sys.exit(1)
    total += len(want)
print(f"{total} expected bytes found")
PY
)"; then
        echo "FAIL asm/$name: $result"
        fail=1
        continue
    fi
    echo "PASS asm/$name ($result; compiled only - no verified NS32000 emulator)"
    passed=$((passed + 1))
done

for src in "$SCRIPT_DIR"/ns32k/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=ns32k --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm_errors/$name: compiled successfully"
        fail=1
        continue
    fi
    if [ -e "$out" ]; then
        echo "FAIL asm_errors/$name: an output file was written despite the error"
        fail=1
        continue
    fi
    if ! grep -qF "line $line:" "$tmpdir/$name.log" || ! grep -qF -- "$want" "$tmpdir/$name.log"; then
        echo "FAIL asm_errors/$name: expected 'line $line:' and '$want' in:"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    echo "PASS asm_errors/$name"
    passed=$((passed + 1))
done

echo "$passed passed"
exit $fail
