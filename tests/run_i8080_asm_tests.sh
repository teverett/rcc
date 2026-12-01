#!/usr/bin/env bash
# Intel 8080 instruction coverage through C `asm { }` blocks.
#
# tests/i8080/asm/*.c: each file's asm block must assemble, and the --format=raw image must
# contain the bytes listed on its "// EXPECT_BYTES:" lines, contiguously and in order.
#
# tests/i8080/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no
# output file.
#
# tests/i8080/exec/*.c: each file is linked --format=raw and run until its halt loop; HL (the
# value main returns) must equal its "// EXPECT:" value. The core is a real 8080, open-simh's
# `altair` simulator (tests/i8080_sim.py), unless the file says "// CORE: z80": that runs it on
# z80-python's Z80 core instead, which executes the 8080's documented instructions identically
# apart from the P flag after arithmetic. DAA's test uses it because open-simh 3.12-3's 8080 DAA
# adds 0x60 whenever the low nibble exceeds 9 and ignores the carry flag, unlike Intel's
# definition.
#
# Usage: tests/run_i8080_asm_tests.sh [path/to/rcc]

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

for src in "$SCRIPT_DIR"/i8080/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=8080 --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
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

for src in "$SCRIPT_DIR"/i8080/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.bin"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=8080 --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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

for src in "$SCRIPT_DIR"/i8080/exec/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/exec_$name.bin"
    want="$(grep -m1 -oE '^// EXPECT: *-?[0-9]+' "$src" | grep -oE '\-?[0-9]+$')"
    if ! "$RCC" --target=8080 --format=raw --out="$bin" "$src" >"$tmpdir/exec_$name.log" 2>&1; then
        echo "FAIL exec/$name: compile error"
        sed 's/^/    /' "$tmpdir/exec_$name.log"
        fail=1
        continue
    fi
    if grep -q '^// CORE: z80' "$src"; then
        core=z80
        got="$(python3 -I - "$bin" 2>&1 <<'PY'
import sys
from z80_python import Z80CPU

data = open(sys.argv[1], "rb").read()
memory = bytearray(0x10000)
memory[0x100:0x100 + len(data)] = data
cpu = Z80CPU(memory.__getitem__, memory.__setitem__)
cpu.pc = 0x100
for _ in range(2_000_000):
    pc = cpu.pc
    cpu.step()
    if cpu.pc == pc:
        break
else:
    sys.exit("simulator never reached the halt loop")
value = (cpu.h << 8) | cpu.l
print(value - 0x10000 if value >= 0x8000 else value)
PY
)"
    else
        core=8080
        got="$(python3 -I "$SCRIPT_DIR/i8080_sim.py" "$bin" 2>&1)"
    fi
    if [ "$got" = "$want" ]; then
        echo "PASS exec/$name ($core core, hl=$got)"
        passed=$((passed + 1))
    else
        echo "FAIL exec/$name ($core core): expected $want, got $got"
        fail=1
    fi
done

echo "$passed passed"
exit $fail
