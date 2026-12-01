#!/usr/bin/env bash
# moarvm checks beyond tests/run_tests.sh --target=moarvm's EXPECT corpus:
#
# tests/moarvm/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an
# error naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no
# output file.
#
# tests/moarvm/exit_status/*.c: each file is compiled and run under `moar`; its exit status
# must equal "// EXPECT_EXIT:" and, if given, its last stdout line "// EXPECT_STDOUT:".
#
# --dump-asm: writes the per-frame listing to build/<name>.moarvm.lst next to (never over) the
# real bytecode written by --out.
#
# Usage: tests/run_moarvm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"
RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v moar >/dev/null 2>&1; then
    echo "moar not found on PATH - install it (e.g. 'brew install moarvm')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

for src in "$SCRIPT_DIR"/moarvm/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.moarvm"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=moarvm --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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

for src in "$SCRIPT_DIR"/moarvm/exit_status/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.moarvm"
    want="$(grep -m1 '^// EXPECT_EXIT:' "$src" | grep -oE '[0-9]+')"
    want_out="$(grep -m1 '^// EXPECT_STDOUT:' "$src" | sed 's#^// EXPECT_STDOUT: *##')"
    if ! "$RCC" --target=moarvm --format=raw --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL exit_status/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    moar "$out" >"$tmpdir/$name.out" 2>&1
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

mkdir -p "$tmpdir/dump"
cp "$SCRIPT_DIR/moarvm/exit_status/main_return_42.c" "$tmpdir/dump/prog.c"
if (cd "$tmpdir/dump" && "$RCC" --target=moarvm --format=raw --dump-asm --out=build/prog.moarvm prog.c) \
        >"$tmpdir/dump.log" 2>&1; then
    lst="$tmpdir/dump/build/prog.moarvm.lst"
    if [ -f "$lst" ] && grep -q "^; frame 0 'entry'" "$lst" && grep -q "^; frame 1 'twice'" "$lst" &&
            grep -q "^    mul_i r" "$lst"; then
        echo "PASS dump_asm/listing (per-frame op listing in build/prog.moarvm.lst)"
        passed=$((passed + 1))
    else
        echo "FAIL dump_asm/listing: listing missing or incomplete"
        fail=1
    fi
    if [ "$(head -c 8 "$tmpdir/dump/build/prog.moarvm" | tr -d '\r\n')" = "MOARVM" ]; then
        moar "$tmpdir/dump/build/prog.moarvm"
        if [ $? -eq 42 ]; then
            echo "PASS dump_asm/bytecode_kept (--out is still the real bytecode)"
            passed=$((passed + 1))
        else
            echo "FAIL dump_asm/bytecode_kept: --out bytecode didn't run"
            fail=1
        fi
    else
        echo "FAIL dump_asm/bytecode_kept: --out file isn't MoarVM bytecode"
        fail=1
    fi
else
    echo "FAIL dump_asm: compile error"
    sed 's/^/    /' "$tmpdir/dump.log"
    fail=1
fi

echo "$passed passed"
exit $fail
