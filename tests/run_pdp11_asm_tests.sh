#!/usr/bin/env bash
# PDP-11 instruction coverage through C `asm { }` blocks.
#
# tests/pdp11/asm/*.c: each file must compile to --format=raw; every "// EXPECT_WORDS:" line is a
# run of octal 16-bit words that must appear contiguously in the image. The image then runs on
# open-simh's `pdp11` (a PDP-11/70 with FP11, via tests/pdp11_sim.py) and every "// EXPECT_REG:"
# line ("name octal", a register or an octal memory address) is compared after it halts, which
# must be at the HALT of the entry sequence (PC 010012 after it).
#
# tests/pdp11/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no
# output file.
#
# Usage: tests/run_pdp11_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v pdp11 >/dev/null 2>&1; then
    echo "pdp11 (open-simh) not found on PATH - install it (e.g. 'brew install open-simh')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/pdp11/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=pdp11 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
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
if len(data) % 2:
    data += b"\x00"
image = [data[i] | data[i + 1] << 8 for i in range(0, len(data), 2)]
runs = [[int(w, 8) for w in line.split(":", 1)[1].split()]
        for line in open(sys.argv[2]) if line.startswith("// EXPECT_WORDS:")]
total = 0
for want in runs:
    if not any(image[at:at + len(want)] == want for at in range(len(image) - len(want) + 1)):
        print("words " + " ".join(f"{w:06o}" for w in want) + " not found in the image")
        sys.exit(1)
    total += len(want)
print(f"{total} expected words found")
PY
)"; then
        echo "FAIL asm/$name: $result"
        fail=1
        continue
    fi
    regs="$(grep -h '^// EXPECT_REG:' "$src" | sed 's#^// EXPECT_REG: *##')"
    if [ -z "$regs" ]; then
        echo "FAIL asm/$name: no EXPECT_REG line"
        fail=1
        continue
    fi
    names="$(echo "$regs" | awk '{print $1}' | tr '\n' ' ')"
    out="$(python3 -I "$SCRIPT_DIR/pdp11_sim.py" "$bin" $names)"
    ok=1
    # The program must stop at the entry sequence's own HALT (010010), not a stray one.
    if ! echo "$out" | grep -q "^HALT instruction, PC: 010012 "; then
        echo "FAIL asm/$name: didn't stop at the program's final HALT"
        echo "$out" | sed 's/^/    /'
        fail=1
        continue
    fi
    while read -r reg value; do
        [ -z "$reg" ] && continue
        got="$(echo "$out" | grep -i "^$reg:" | head -1 | awk '{print $2}')"
        if [ "$got" != "$value" ]; then
            echo "FAIL asm/$name: $reg expected $value, got '${got}'"
            echo "$out" | sed 's/^/    /'
            ok=0
        fi
    done <<<"$regs"
    if [ $ok = 1 ]; then
        echo "PASS asm/$name ($result; executed on open-simh pdp11)"
        passed=$((passed + 1))
    else
        fail=1
    fi
done

for src in "$SCRIPT_DIR"/pdp11/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=pdp11 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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
