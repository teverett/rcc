#!/usr/bin/env bash
# Runs the Intellivision runtime library (src/rt/intv) tests in tests/intv/ on
# tests/cp1610_sim.py's Intellivision memory map.
#
# Usage: tests/run_intv_rt_tests.sh [path/to/rcc]
#
# Each test is linked with intv.lib into a cartridge image and run to HLT. Header comments say
# what to check:
#   // EXPECT: N                     main's return value
#   // DUMP: ADDR:COUNT = W W ...     hex words at ADDR afterwards (STIC registers as written)
#   // MODE: <mode> display: <on|off> the STIC display mode and display-enable state
#   // CONTROLLER: RIGHT,LEFT         values the PSG ports R14/R15 read back
set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"
INTV_DIR="$SCRIPT_DIR/../src/rt/intv"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT

if ! "$RCC" --target=cp1610-intv --format=coff --out="$tmpdir/intv.lib" "$INTV_DIR/intv.c" >"$tmpdir/lib.log" 2>&1; then
    echo "FAIL intv.lib: compile error"
    sed 's/^/    /' "$tmpdir/lib.log"
    exit 1
fi

fail=0
for src in "$SCRIPT_DIR"/intv/*.c; do
    name="$(basename "$src" .c)"
    obj="$tmpdir/$name.o"
    bin="$tmpdir/$name.bin"
    if ! "$RCC" --platform=cp1610-intv-raw --out="$obj" "$src" >"$tmpdir/$name.log" 2>&1 ||
        ! "$RCC" --link --platform=cp1610-intv-intvbin --out="$bin" "$obj" "$tmpdir/intv.lib" >>"$tmpdir/$name.log" 2>&1; then
        echo "FAIL $name: build error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi

    controller="$(sed -n 's|^// CONTROLLER: *||p' "$src")"
    sim_args=(--machine=intv)
    [ -n "$controller" ] && sim_args+=(--controller="$controller")
    while read -r spec; do
        sim_args+=(--dump="$spec")
    done < <(sed -n 's|^// DUMP: *\([^ ]*\) *=.*|\1|p' "$src")

    out="$(python3 "$SCRIPT_DIR/cp1610_sim.py" "$bin" "${sim_args[@]}")"
    ok=1
    expect="$(sed -n 's|^// EXPECT: *||p' "$src")"
    got="$(printf '%s\n' "$out" | head -n 1)"
    if [ "$got" != "$expect" ]; then
        echo "FAIL $name: expected r0=$expect, got $got"
        ok=0
    fi
    while IFS= read -r line; do
        spec="${line%% =*}"
        words="${line#*= }"
        addr=$(printf '%04X' "$(( ${spec%%:*} ))")
        if ! printf '%s\n' "$out" | grep -qx "$addr: $words"; then
            echo "FAIL $name: expected $addr: $words, got $(printf '%s\n' "$out" | grep "^$addr:")"
            ok=0
        fi
    done < <(sed -n 's|^// DUMP: *||p' "$src")
    mode="$(sed -n 's|^// MODE: *||p' "$src")"
    if [ -n "$mode" ] && ! printf '%s\n' "$out" | grep -qx "mode: $mode"; then
        echo "FAIL $name: expected mode: $mode, got $(printf '%s\n' "$out" | grep '^mode:')"
        ok=0
    fi
    if [ "$ok" = 1 ]; then
        echo "PASS $name"
    else
        fail=1
    fi
done

exit $fail
