#!/usr/bin/env bash
# parrotvm checks beyond tests/run_tests.sh --target=parrotvm's EXPECT corpus:
#
# tests/parrotvm/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no
# output file.
#
# tests/parrotvm/exit_status/*.c: each file is compiled and run on tests/parrot_pir_sim.py; its
# exit status must equal "// EXPECT_EXIT:" and, if given, its last stdout line
# "// EXPECT_STDOUT:".
#
# Manifest through C: every `asm` example in tests/isa/parrotvm.txt is placed in one C
# function's asm { } block and compiled; every line must reach the PIR unchanged.
#
# --dump-asm: the listing and the real output share build/<name>.pir; the file left behind must
# be the whole runnable program.
#
# Usage: tests/run_parrotvm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"
RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")"
SIM="$SCRIPT_DIR/parrot_pir_sim.py"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v python3 >/dev/null 2>&1; then
    echo "python3 not found on PATH - needed for tests/parrot_pir_sim.py" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/parrotvm/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.pir"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=parrotvm --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm_errors/$name: compiled successfully"
        fail=1
        continue
    fi
    if ! grep -qF "line $line:" "$tmpdir/$name.log" || ! grep -qF "$want" "$tmpdir/$name.log"; then
        echo "FAIL asm_errors/$name: expected 'line $line:' and '$want'"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    if [ -e "$out" ]; then
        echo "FAIL asm_errors/$name: output file was written"
        fail=1
        continue
    fi
    echo "PASS asm_errors/$name"
    passed=$((passed + 1))
done

for src in "$SCRIPT_DIR"/parrotvm/exit_status/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.pir"
    want="$(grep -m1 '^// EXPECT_EXIT:' "$src" | grep -oE '[0-9]+')"
    want_out="$(grep -m1 '^// EXPECT_STDOUT:' "$src" | sed 's#^// EXPECT_STDOUT: *##')"
    if ! "$RCC" --target=parrotvm --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL exit_status/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    python3 "$SIM" "$out" >"$tmpdir/$name.out" 2>&1
    status=$?
    got_out="$(tail -n 1 "$tmpdir/$name.out")"
    if [ "$status" != "$want" ]; then
        echo "FAIL exit_status/$name: exit status $status, expected $want"
        sed 's/^/    /' "$tmpdir/$name.out"
        fail=1
    elif [ -n "$want_out" ] && [ "$got_out" != "$want_out" ]; then
        echo "FAIL exit_status/$name: printed '$got_out', expected '$want_out'"
        fail=1
    else
        echo "PASS exit_status/$name (exit $status)"
        passed=$((passed + 1))
    fi
done

manifest_c="$tmpdir/manifest_ops.c"
grep -v '^#' "$SCRIPT_DIR/isa/parrotvm.txt" | awk -F' [|] ' 'NF == 5 && $5 == "asm" {print $4}' >"$tmpdir/examples.txt"
{
    echo "int main() {"
    echo "    asm {"
    echo "    target:"
    sed 's/^/        /' "$tmpdir/examples.txt"
    echo "    }"
    echo "    return 0;"
    echo "}"
} >"$manifest_c"
count="$(wc -l <"$tmpdir/examples.txt" | tr -d ' ')"
if "$RCC" --target=parrotvm --format=raw --out="$tmpdir/manifest_ops.pir" "$manifest_c" >"$tmpdir/manifest.log" 2>&1; then
    missing=0
    while IFS= read -r ex; do
        if ! grep -qxF "        $ex" "$tmpdir/manifest_ops.pir"; then
            echo "FAIL manifest_through_c: '$ex' missing from the PIR"
            missing=1
        fi
    done <"$tmpdir/examples.txt"
    if [ "$missing" = 0 ] && [ "$count" -gt 1000 ]; then
        echo "PASS manifest_through_c ($count op examples accepted from C)"
        passed=$((passed + 1))
    else
        fail=1
    fi
else
    echo "FAIL manifest_through_c: compile error"
    sed 's/^/    /' "$tmpdir/manifest.log" | head -n 5
    fail=1
fi

mkdir -p "$tmpdir/dump"
cp "$SCRIPT_DIR/parrotvm/exit_status/main_return_42.c" "$tmpdir/dump/prog.c"
if (cd "$tmpdir/dump" && "$RCC" --target=parrotvm --format=raw --dump-asm --out=build/prog.pir prog.c) \
        >"$tmpdir/dump.log" 2>&1; then
    python3 "$SIM" "$tmpdir/dump/build/prog.pir" >/dev/null 2>&1
    status=$?
    if [ "$status" -eq 42 ] && grep -q "^.sub '_start' :main" "$tmpdir/dump/build/prog.pir" &&
            grep -q "^.sub 'fn_twice'" "$tmpdir/dump/build/prog.pir"; then
        echo "PASS dump_asm/output_is_whole_program"
        passed=$((passed + 1))
    else
        echo "FAIL dump_asm/output_is_whole_program: exit $status"
        fail=1
    fi
else
    echo "FAIL dump_asm: compile error"
    sed 's/^/    /' "$tmpdir/dump.log"
    fail=1
fi

echo "$passed passed"
exit $fail
