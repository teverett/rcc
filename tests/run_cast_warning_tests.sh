#!/usr/bin/env bash
# Checks the explicit-cast warnings IRBuilder emits: a narrowing cast or a same-width
# signedness flip of an integer warns; a cast to or from a pointer type never reports a
# signedness change, since a pointer's value has no sign.
#
# Usage: tests/run_cast_warning_tests.sh [path/to/rcc]

set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
RCC="${1:-$ROOT_DIR/build/bin/rcc}"
RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")"

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"

fail=0
# expect NAME PATTERN|"" BODY: compiles BODY as main()'s statements for 8086 and checks
# that stderr matches PATTERN (or is empty for "").
expect() {
    local name="$1" pattern="$2" body="$3"
    printf 'char c[4];\nunsigned char u[4];\nint i;\nunsigned int w;\nint main() {\n%s\nreturn 0;\n}\n' \
        "$body" >t.c
    local out
    out="$("$RCC" --target=8086 --format=raw --out=t.bin t.c 2>&1 >/dev/null || true)"
    local ok=0
    if [ -z "$pattern" ]; then
        [ -z "$out" ] && ok=1
    else
        echo "$out" | grep -q -- "$pattern" && ok=1
    fi
    if [ "$ok" = "1" ]; then
        echo "PASS $name"
    else
        echo "FAIL $name: got '$out'"
        fail=1
    fi
}

expect char_ptr_to_unsigned_int_no_warning "" "w = (unsigned int)&c[0];"
expect char_ptr_to_unsigned_char_ptr_no_warning "" "u[0] = *(unsigned char *)&c[0];"
expect unsigned_char_ptr_to_int_no_warning "" "i = (int)&u[0];"
expect int_to_unsigned_int_warns "changes signedness" "w = (unsigned int)i;"
expect int_to_char_warns_narrowing "narrows the value" "c[0] = (char)i;"
expect pointer_to_char_warns_narrowing "narrows the value" "c[0] = (char)&u[0];"

exit $fail
