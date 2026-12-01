#!/usr/bin/env bash
# saturn instruction coverage through C `asm { }` blocks, run on tests/saturn_sim.py.
#
# tests/saturn/asm/*.c: each file must compile to a --format=raw image containing, for every
# "// EXPECT_BYTES:" line, that line's bytes contiguously and in order; then the image runs on
# tests/saturn_sim.py and main's result (register a at `halt`) must equal "// EXPECT:".
#
# tests/saturn/asm_errors/*.c: each file must fail to compile, both as a whole program
# (--format=raw) and as a relocatable object (--format=coff), with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:", containing the "// EXPECT_ERROR:" text and the
# offending source text ("// EXPECT_ERROR_TEXT:"), and no output file.
#
# tests/saturn/*.c: each file runs as a whole program; main's result must equal "// EXPECT:".
#
# tests/saturn/link/<case>_a.c and <case>_b.c: each is compiled separately to --format=coff,
# the two objects are linked with --link --format=raw, and main's result must equal the
# "// EXPECT:" in <case>_a.c.
#
# Usage: tests/run_saturn_asm_tests.sh [path/to/rcc]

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

for src in "$SCRIPT_DIR"/saturn/asm/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --target=saturn --format=raw --out="$bin" "$src" >"$tmpdir/$name.log" 2>&1; then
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
    if ! found="$(grep -h '^// EXPECT_BYTES:' "$src" | sed 's#^// EXPECT_BYTES:##' | python3 -I -c '
import sys

image = open(sys.argv[1], "rb").read()
total = 0
for n, line in enumerate(sys.stdin, 1):
    expected = bytes(int(b, 16) for b in line.split())
    if image.find(expected) < 0:
        print(f"EXPECT_BYTES line {n} ({len(expected)} bytes) not found in the {len(image)}-byte image")
        sys.exit(1)
    total += len(expected)
print(f"{n} byte sequences, {total} bytes")
' "$bin")"; then
        echo "FAIL asm/$name: $found"
        fail=1
        continue
    fi
    want="$(grep -m1 -oE '^// EXPECT: *-?[0-9]+' "$src" | grep -oE '\-?[0-9]+$')"
    got="$(python3 -I "$SCRIPT_DIR/saturn_sim.py" "$bin" 2>&1 | head -1)"
    if [ -z "$want" ] || [ "$got" != "$want" ]; then
        echo "FAIL asm/$name: expected ${want:-<no EXPECT line>}, got $got"
        fail=1
        continue
    fi
    echo "PASS asm/$name ($found, result=$got)"
    passed=$((passed + 1))
done

for src in "$SCRIPT_DIR"/saturn/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    text="$(grep -m1 '^// EXPECT_ERROR_TEXT:' "$src" | sed 's#^// EXPECT_ERROR_TEXT: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    ok=1
    for fmt in raw coff; do
        out="$tmpdir/$name.$fmt"
        if "$RCC" --target=saturn --format="$fmt" --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
            echo "FAIL asm_errors/$name: compiled successfully (--format=$fmt)"
            ok=0
            break
        fi
        if [ -e "$out" ]; then
            echo "FAIL asm_errors/$name: an output file was written despite the error (--format=$fmt)"
            ok=0
            break
        fi
        if ! grep -qF "line $line:" "$tmpdir/$name.log" || ! grep -qF "$want" "$tmpdir/$name.log" ||
                ! grep -qF "$text" "$tmpdir/$name.log"; then
            echo "FAIL asm_errors/$name (--format=$fmt): expected 'line $line:', '$want' and \"$text\" in:"
            sed 's/^/    /' "$tmpdir/$name.log"
            ok=0
            break
        fi
    done
    if [ "$ok" = 1 ]; then
        echo "PASS asm_errors/$name"
        passed=$((passed + 1))
    else
        fail=1
    fi
done

run_sim() {
    local src="$1" bin="$2" label="$3"
    local want got
    want="$(grep -m1 -oE '^// EXPECT: *-?[0-9]+' "$src" | grep -oE '\-?[0-9]+$')"
    got="$(python3 -I "$SCRIPT_DIR/saturn_sim.py" "$bin" 2>&1 | head -1)"
    if [ -z "$want" ] || [ "$got" != "$want" ]; then
        echo "FAIL $label: expected ${want:-<no EXPECT line>}, got $got"
        return 1
    fi
    echo "PASS $label (result=$got)"
    return 0
}

for src in "$SCRIPT_DIR"/saturn/*.c; do
    name="$(basename "$src" .c)"
    bin="$tmpdir/exec_$name.bin"
    if ! "$RCC" --target=saturn --format=raw --out="$bin" "$src" >"$tmpdir/exec_$name.log" 2>&1; then
        echo "FAIL exec/$name: compile error"
        sed 's/^/    /' "$tmpdir/exec_$name.log"
        fail=1
        continue
    fi
    if run_sim "$src" "$bin" "exec/$name"; then
        passed=$((passed + 1))
    else
        fail=1
    fi
done

for a in "$SCRIPT_DIR"/saturn/link/*_a.c; do
    name="$(basename "$a" _a.c)"
    b="$SCRIPT_DIR/saturn/link/${name}_b.c"
    log="$tmpdir/link_$name.log"
    if ! "$RCC" --target=saturn --format=coff --out="$tmpdir/${name}_a.o" "$a" >"$log" 2>&1 ||
            ! "$RCC" --target=saturn --format=coff --out="$tmpdir/${name}_b.o" "$b" >>"$log" 2>&1 ||
            ! "$RCC" --link --target=saturn --format=raw --out="$tmpdir/link_$name.bin" \
                "$tmpdir/${name}_a.o" "$tmpdir/${name}_b.o" >>"$log" 2>&1; then
        echo "FAIL link/$name: compile or link error"
        sed 's/^/    /' "$log"
        fail=1
        continue
    fi
    if run_sim "$a" "$tmpdir/link_$name.bin" "link/$name"; then
        passed=$((passed + 1))
    else
        fail=1
    fi
done

echo "$passed passed"
exit $fail
