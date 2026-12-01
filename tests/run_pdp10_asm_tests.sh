#!/usr/bin/env bash
# PDP-10 instruction coverage through C `asm { }` blocks.
#
# tests/pdp10/asm/*.c: each file must compile to --format=raw; every "// EXPECT_WORDS:" line is a
# run of octal 36-bit words that must appear contiguously in the image. Each "// EXPECT_AC:" line
# ("ACn octal") is checked after the image runs on open-simh's `pdp10` (a KS10) via
# tests/pdp10_rim10.py.
#
# tests/pdp10/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no
# output file.
#
# Usage: tests/run_pdp10_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v pdp10 >/dev/null 2>&1; then
    echo "pdp10 (open-simh) not found on PATH - install it (e.g. 'brew install open-simh')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/pdp10/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=pdp10 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    if ! grep -q '^// EXPECT_WORDS:' "$src"; then
        echo "FAIL asm/$name: no EXPECT_WORDS line"
        fail=1
        continue
    fi
    if ! result="$(python3 -I - "$bin" "$src" <<'PY'
import sys
data = open(sys.argv[1], "rb").read()
image = [(data[i] & 0xF) << 32 | data[i + 1] << 24 | data[i + 2] << 16 | data[i + 3] << 8 | data[i + 4]
         for i in range(0, len(data), 5)]
runs = [[int(w, 8) for w in line.split(":", 1)[1].split()]
        for line in open(sys.argv[2]) if line.startswith("// EXPECT_WORDS:")]
total = 0
for want in runs:
    if not any(image[at:at + len(want)] == want for at in range(len(image) - len(want) + 1)):
        print("words " + " ".join(f"{w:012o}" for w in want) + " not found in the image")
        sys.exit(1)
    total += len(want)
print(f"{total} expected words found")
PY
)"; then
        echo "FAIL asm/$name: $result"
        fail=1
        continue
    fi
    regs="$(grep -h '^// EXPECT_AC:' "$src" | sed 's#^// EXPECT_AC: *##')"
    if [ -z "$regs" ]; then
        echo "FAIL asm/$name: no EXPECT_AC line"
        fail=1
        continue
    fi
    names="$(echo "$regs" | awk '{print $1}' | tr '\n' ' ')"
    out="$(python3 -I "$SCRIPT_DIR/pdp10_rim10.py" "$bin" $names)"
    ok=1
    while read -r reg value; do
        [ -z "$reg" ] && continue
        got="$(echo "$out" | grep -i "^$reg:" | awk '{print $2}')"
        if [ "$got" != "$value" ]; then
            echo "FAIL asm/$name: $reg expected $value, got '${got}'"
            ok=0
        fi
    done <<<"$regs"
    if [ $ok = 1 ]; then
        echo "PASS asm/$name ($result; executed on open-simh pdp10)"
        passed=$((passed + 1))
    else
        fail=1
    fi
done

for src in "$SCRIPT_DIR"/pdp10/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=pdp10 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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
