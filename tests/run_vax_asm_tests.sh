#!/usr/bin/env bash
# VAX instruction coverage through C `asm { }` blocks.
#
# tests/vax/asm/*.c: each file must compile to --format=raw (--target=vax-KA780); every
# "// EXPECT_BYTES:" line is a run of hex bytes that must appear contiguously in the image. The
# image then runs on open-simh's `vax780` (via tests/vax_sim.py) and every "// EXPECT_REG:" line
# ("name hex", a register or a hex memory address) is compared after it halts, which must be at
# the HALT of the entry sequence (PC 0000400F after it).
#
# tests/vax/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an error
# naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no output
# file.
#
# Usage: tests/run_vax_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v vax780 >/dev/null 2>&1; then
    echo "vax780 (open-simh) not found on PATH - install it (e.g. 'brew install open-simh')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/vax/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=vax-KA780 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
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
    regs="$(grep -h '^// EXPECT_REG:' "$src" | sed 's#^// EXPECT_REG: *##')"
    if [ -z "$regs" ]; then
        echo "FAIL asm/$name: no EXPECT_REG line"
        fail=1
        continue
    fi
    names="$(echo "$regs" | awk '{print $1}' | tr '\n' ' ')"
    out="$(python3 -I "$SCRIPT_DIR/vax_sim.py" "$bin" $names)"
    # The program must stop at the entry sequence's own HALT (at 400E), not a stray one.
    if ! echo "$out" | grep -q "^HALT instruction, PC: 0000400F "; then
        echo "FAIL asm/$name: didn't stop at the program's final HALT"
        echo "$out" | sed 's/^/    /'
        fail=1
        continue
    fi
    ok=1
    while read -r reg value; do
        [ -z "$reg" ] && continue
        got="$(echo "$out" | grep -i "^$reg:" | head -1 | awk '{print $2}')"
        if [ "$(echo "$got" | tr 'a-f' 'A-F')" != "$(echo "$value" | tr 'a-f' 'A-F')" ]; then
            echo "FAIL asm/$name: $reg expected $value, got '${got}'"
            echo "$out" | sed 's/^/    /'
            ok=0
        fi
    done <<<"$regs"
    if [ $ok = 1 ]; then
        echo "PASS asm/$name ($result; executed on open-simh vax780)"
        passed=$((passed + 1))
    else
        fail=1
    fi
done

for src in "$SCRIPT_DIR"/vax/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=vax-KA780 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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
