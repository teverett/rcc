#!/usr/bin/env bash
# PDP-7 instruction coverage through C `asm { }` blocks.
#
# tests/pdp7/asm/*.c: each file must compile; its --format=a7out listing must contain the octal
# words on its "// EXPECT_WORDS:" lines: each line contiguously, the lines in order. When it has "// EXPECT_REG:"
# lines ("NAME octal", NAME a register such as AC, L, MQ, SC, EXTM, or an octal memory address),
# the --format=rim image is loaded at 010000 on open-simh's `pdp7`, run until it halts, and each
# name is examined. Optional lines:
#   // SIMH: <command>         run before loading (e.g. "d sr 123", "set cpu noeae")
#   // PTR: <hex bytes>        attached to the paper-tape reader
#   // EXPECT_TTY: <text>      must appear in the simulator's console output
#   // EXPECT_PTP: <hex bytes> exact contents of the attached paper-tape punch file
#
# tests/pdp7/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an error
# naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no output file.
#
# Then a few separate-compilation cases check that external symbols in `asm { }` words relocate.
#
# Usage: tests/run_pdp7_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v pdp7 >/dev/null 2>&1; then
    echo "pdp7 (open-simh) not found on PATH - install it (e.g. 'brew install open-simh')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
fail=0
passed=0

run_with_timeout() {
    local secs="$1"
    shift
    "$@" &
    local pid=$!
    (sleep "$secs" && kill -9 "$pid" 2>/dev/null) &
    local watcher=$!
    wait "$pid" 2>/dev/null
    local status=$?
    kill "$watcher" 2>/dev/null
    wait "$watcher" 2>/dev/null
    return $status
}

for src in "$SCRIPT_DIR"/pdp7/asm/*.c; do
    name="$(basename "$src" .c)"
    lst="$tmpdir/$name.lst"
    if ! "$RCC" --target=pdp7 --format=a7out --out="$lst" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    words="$(grep -h '^// EXPECT_WORDS:' "$src" | sed 's#^// EXPECT_WORDS:##' | tr '\n' '|')"
    if [ -z "$words" ]; then
        echo "FAIL asm/$name: no EXPECT_WORDS line"
        fail=1
        continue
    fi
    # Each EXPECT_WORDS line is one contiguous run of words; the runs appear in order.
    if ! result="$(python3 -I - "$lst" "$words" <<'PY'
import sys

listing = [int(line.split()[1], 8) for line in open(sys.argv[1]) if line.strip()]
runs = [[int(w, 8) for w in run.split()] for run in sys.argv[2].split("|") if run.strip()]
at = 0
total = 0
for want in runs:
    for k in range(at, len(listing) - len(want) + 1):
        if listing[k:k + len(want)] == want:
            at = k + len(want)
            total += len(want)
            break
    else:
        print("run '" + " ".join(f"{w:06o}" for w in want) + f"' not found after word {at}")
        sys.exit(1)
print(f"{total} words in {len(runs)} runs")
sys.exit(0)
PY
)"; then
        echo "FAIL asm/$name: $result"
        fail=1
        continue
    fi

    regs="$(grep -h '^// EXPECT_REG:' "$src" | sed 's#^// EXPECT_REG: *##')"
    tty="$(grep -h '^// EXPECT_TTY:' "$src" | sed 's#^// EXPECT_TTY: *##')"
    ptp="$(grep -h '^// EXPECT_PTP:' "$src" | sed 's#^// EXPECT_PTP: *##')"
    if [ -z "$regs" ] && [ -z "$tty" ] && [ -z "$ptp" ]; then
        echo "PASS asm/$name ($result; encoding only)"
        passed=$((passed + 1))
        continue
    fi

    rim="$tmpdir/$name.rim"
    if ! "$RCC" --target=pdp7 --format=rim --out="$rim" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: rim compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    ptr="$(grep -h '^// PTR:' "$src" | sed 's#^// PTR: *##')"
    reader="$tmpdir/$name.ptr"
    if [ -n "$ptr" ]; then
        python3 -I -c 'import sys; open(sys.argv[1], "wb").write(bytes(int(b, 16) for b in sys.argv[2:]))' "$reader" $ptr
    fi
    simfile="$tmpdir/$name.simh"
    outfile="$tmpdir/$name.out"
    punch="$tmpdir/$name.ptp"
    {
        grep -h '^// SIMH:' "$src" | sed 's#^// SIMH: *##'
        [ -n "$ptp" ] && echo "attach ptp $punch"
        [ -n "$ptr" ] && echo "attach ptr $reader"
        echo "load $rim 10000"
        echo "go 10000"
        echo "$regs" | while read -r reg _; do [ -n "$reg" ] && echo "e $reg"; done
        [ -n "$ptp" ] && echo "detach ptp"
        echo "quit"
    } >"$simfile"
    run_with_timeout 10 bash -c "pdp7 '$simfile' </dev/null >'$outfile' 2>&1"

    ok=1
    while read -r reg value; do
        [ -z "$reg" ] && continue
        got="$(grep -i "^$reg:" "$outfile" | head -1 | awk '{print $2}')"
        if [ "$got" != "$value" ]; then
            echo "FAIL asm/$name: $reg expected $value, got '${got}'"
            sed 's/^/    /' "$outfile"
            ok=0
            break
        fi
    done <<<"$regs"
    if [ $ok = 1 ] && [ -n "$tty" ] && ! grep -qF -- "$tty" "$outfile"; then
        echo "FAIL asm/$name: console output lacks '$tty'"
        sed 's/^/    /' "$outfile"
        ok=0
    fi
    if [ $ok = 1 ] && [ -n "$ptp" ]; then
        gotp="$(python3 -I -c 'import sys; print(" ".join(f"0x{b:02x}" for b in open(sys.argv[1], "rb").read()))' "$punch" 2>/dev/null)"
        if [ "$gotp" != "$ptp" ]; then
            echo "FAIL asm/$name: punch expected '$ptp', got '$gotp'"
            ok=0
        fi
    fi
    if [ $ok = 1 ]; then
        echo "PASS asm/$name ($result; executed on open-simh pdp7)"
        passed=$((passed + 1))
    else
        fail=1
    fi
done

for src in "$SCRIPT_DIR"/pdp7/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.rim"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=pdp7 --format=rim --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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

# Separate compilation: an external symbol OR-combined into an `asm { }` word keeps a following
# `+N`, whatever address the linker gives it. The defining object is padded by 0-3 words so the
# array's address takes different low bits.
link_dir="$tmpdir/link"
mkdir -p "$link_dir"
cat >"$link_dir/b.c" <<'CSRC'
extern int arr[8];
int r;
int s;
int get(void) {
    asm {
        lac G_arr+5
        dac G_r
        lac i lk_p
        dac G_s
        jmp lk_end
lk_p:   G_arr+6
lk_end: nop
    }
    return r * 100 + s;
}
CSRC
for pad in 0 1 2 3; do
    {
        for k in $(seq 1 "$pad"); do echo "int pad$k;"; done
        echo "int arr[8] = {1, 2, 3, 4, 5, 60, 7, 8};"
        echo "int get(void);"
        echo "int main() { return get(); }"
    } >"$link_dir/a$pad.c"
    name="link/external_addend_pad$pad"
    if ! "$RCC" --target=pdp7 --format=coff --out="$link_dir/a$pad.o" "$link_dir/a$pad.c" >"$link_dir/log" 2>&1 ||
        ! "$RCC" --target=pdp7 --format=coff --out="$link_dir/b.o" "$link_dir/b.c" >>"$link_dir/log" 2>&1 ||
        ! "$RCC" --target=pdp7 --link --format=rim --out="$link_dir/t$pad.rim" "$link_dir/a$pad.o" "$link_dir/b.o" \
            >>"$link_dir/log" 2>&1; then
        echo "FAIL $name: build error"
        sed 's/^/    /' "$link_dir/log"
        fail=1
        continue
    fi
    printf 'load %s 10000\ngo 10000\ne ac\nquit\n' "$link_dir/t$pad.rim" >"$link_dir/s.simh"
    run_with_timeout 10 bash -c "pdp7 '$link_dir/s.simh' </dev/null >'$link_dir/out' 2>&1"
    got="$(grep '^AC:' "$link_dir/out" | awk '{print $2}')"
    # arr[5] * 100 + arr[6] = 6007 = 013567 octal
    if [ "$got" = "013567" ]; then
        echo "PASS $name"
        passed=$((passed + 1))
    else
        echo "FAIL $name: AC expected 013567, got '$got'"
        fail=1
    fi
done

# OR-combining an external symbol into an address that already has bits set can't be relocated.
cat >"$link_dir/c.c" <<'CSRC'
extern int arr[8];
int get(void) {
    asm {
        lac 3 G_arr
    }
    return 0;
}
CSRC
if "$RCC" --target=pdp7 --format=coff --out="$link_dir/c.o" "$link_dir/c.c" >"$link_dir/log" 2>&1; then
    echo "FAIL link/external_or_nonzero_address: compiled successfully"
    fail=1
elif [ -e "$link_dir/c.o" ] ||
    ! grep -qF "line 4: asm { ... }: external symbol 'G_arr' can't be OR-combined into a nonzero address" "$link_dir/log"; then
    echo "FAIL link/external_or_nonzero_address: unexpected result:"
    sed 's/^/    /' "$link_dir/log"
    fail=1
else
    echo "PASS link/external_or_nonzero_address"
    passed=$((passed + 1))
fi

echo "$passed passed"
exit $fail
