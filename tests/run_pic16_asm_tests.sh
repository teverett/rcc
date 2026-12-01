#!/usr/bin/env bash
# Microchip PIC16 (mid-range) instruction coverage through C `asm { }` blocks, run on gpsim.
#
# tests/pic16/asm/*.c: each file must compile to a --format=hex image containing the 14-bit
# instruction words listed on its "// EXPECT_WORDS:" lines, contiguously and in order; then the
# image runs on gpsim's PIC16F84 (tests/pic16_sim.py) and main's result must equal "// EXPECT:".
#
# tests/pic16/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:", containing the "// EXPECT_ERROR:" text and the
# offending source text ("// EXPECT_ERROR_TEXT:"), and no output file.
#
# tests/pic16/*.c: each file runs on gpsim; main's result must equal "// EXPECT:".
#
# Usage: tests/run_pic16_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v gpsim >/dev/null 2>&1; then
    echo "gpsim (the GNU PIC simulator) not found - install it (e.g. 'brew install gpsim' or 'apt install gpsim')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

run_sim() {
    local src="$1" hex="$2" label="$3"
    local want got
    want="$(grep -m1 -oE '^// EXPECT: *-?[0-9]+' "$src" | grep -oE '\-?[0-9]+$')"
    if [ -z "$want" ]; then
        echo "FAIL $label: no EXPECT line"
        return 1
    fi
    got="$(python3 "$SCRIPT_DIR/pic16_sim.py" "$hex" 2>&1 | head -1)"
    if [ "$got" != "$want" ]; then
        echo "FAIL $label: expected $want, got $got"
        return 1
    fi
    echo "PASS $label (gpsim, result=$got)"
    return 0
}

for src in "$SCRIPT_DIR"/pic16/asm/*.c; do
    name="$(basename "$src" .c)"
    hex="$tmpdir/$name.hex"
    if ! "$RCC" --target=pic16 --format=hex --out="$hex" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    words="$(grep -h '^// EXPECT_WORDS:' "$src" | sed 's#^// EXPECT_WORDS:##' | tr '\n' ' ')"
    if [ -z "$words" ]; then
        echo "FAIL asm/$name: no EXPECT_WORDS line"
        fail=1
        continue
    fi
    if ! result="$(python3 -I - "$hex" $words <<'PY'
import sys

image = []
for rec in open(sys.argv[1]):
    rec = rec.strip()
    if len(rec) < 11 or rec[7:9] != "00":
        continue
    count, addr = int(rec[1:3], 16), int(rec[3:7], 16) // 2
    data = bytes.fromhex(rec[9:9 + 2 * count])
    for i in range(0, count, 2):
        while len(image) <= addr + i // 2:
            image.append(None)
        image[addr + i // 2] = data[i] | data[i + 1] << 8
expected = [int(w, 16) for w in sys.argv[2:]]
for at in range(len(image) - len(expected) + 1):
    if image[at:at + len(expected)] == expected:
        print(f"{len(expected)} words at word {at:#x}")
        sys.exit(0)
print(f"expected {len(expected)} words not found in the {len(image)}-word image")
sys.exit(1)
PY
)"; then
        echo "FAIL asm/$name: $result"
        fail=1
        continue
    fi
    if run_sim "$src" "$hex" "asm/$name, $result"; then
        passed=$((passed + 1))
    else
        fail=1
    fi
done

for src in "$SCRIPT_DIR"/pic16/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.hex"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    text="$(grep -m1 '^// EXPECT_ERROR_TEXT:' "$src" | sed 's#^// EXPECT_ERROR_TEXT: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=pic16 --format=hex --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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

for src in "$SCRIPT_DIR"/pic16/*.c; do
    name="$(basename "$src" .c)"
    hex="$tmpdir/exec_$name.hex"
    if ! "$RCC" --target=pic16 --format=hex --out="$hex" "$src" >"$tmpdir/exec_$name.log" 2>&1; then
        echo "FAIL exec/$name: compile error"
        sed 's/^/    /' "$tmpdir/exec_$name.log"
        fail=1
        continue
    fi
    if run_sim "$src" "$hex" "exec/$name"; then
        passed=$((passed + 1))
    else
        fail=1
    fi
done

echo "$passed passed"
exit $fail
