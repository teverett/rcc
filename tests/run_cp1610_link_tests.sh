#!/usr/bin/env bash
# Separately compiles each tests/cp1610_link/*_main.c and its *_lib.c partner for
# --target=cp1610, links them with --link, and runs the image on tests/cp1610_sim.py, checking
# main's return value against the `// EXPECT: N` line. Each pair is linked once from COFF and
# once from ELF objects.
#
# Usage: tests/run_cp1610_link_tests.sh [path/to/rcc]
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
for main in "$SCRIPT_DIR"/cp1610_link/*_main.c; do
    stem="$(basename "$main" _main.c)"
    lib="$SCRIPT_DIR/cp1610_link/${stem}_lib.c"
    expect="$(sed -n 's|^// EXPECT: *||p' "$main")"
    for fmt in coff elf; do
        name="$stem-$fmt"
        if ! "$RCC" --target=cp1610 --format=$fmt --out="$tmpdir/$name-main.o" "$main" >"$tmpdir/$name.log" 2>&1 ||
            ! "$RCC" --target=cp1610 --format=$fmt --out="$tmpdir/$name-lib.o" "$lib" >>"$tmpdir/$name.log" 2>&1 ||
            ! "$RCC" --link --target=cp1610 --format=raw --out="$tmpdir/$name.bin" \
                "$tmpdir/$name-main.o" "$tmpdir/$name-lib.o" >>"$tmpdir/$name.log" 2>&1; then
            echo "FAIL $name: build error"
            sed 's/^/    /' "$tmpdir/$name.log"
            fail=1
            continue
        fi
        got="$(python3 "$SCRIPT_DIR/cp1610_sim.py" "$tmpdir/$name.bin" | head -n 1)"
        if [ "$got" = "$expect" ]; then
            echo "PASS $name (r0=$got)"
        else
            echo "FAIL $name: expected $expect, got $got"
            fail=1
        fi
    done
done
exit $fail
