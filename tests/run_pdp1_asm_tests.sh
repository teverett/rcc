#!/usr/bin/env bash
# PDP-1 instruction coverage through C `asm { }` blocks.
#
# tests/pdp1/asm/*.c: each file must compile; its --format=list listing must contain the octal
# words on its "// EXPECT_WORDS:" lines, contiguously and in order. When it has "// EXPECT_REG:"
# lines ("REG octal"), the --format=rim tape is booted on open-simh's `pdp1` and each register is
# compared after the program halts. Optional lines:
#   // SIMH: <command>         run before booting (e.g. "set cpu mdv", "d ss 12")
#   // PTR_APPEND: <hex bytes> appended to the tape after the program, read by rpa/rpb
#   // EXPECT_TTY: <text>      must appear in the simulator's console output
#   // EXPECT_PTP: <hex bytes> exact contents of the attached paper-tape punch file
#
# tests/pdp1/asm_errors/*.c: each file must fail to compile with a non-zero exit status, an error
# naming "line <EXPECT_ERROR_LINE>:" and containing the "// EXPECT_ERROR:" text, and no output file.
#
# Usage: tests/run_pdp1_asm_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RCC="${1:-$SCRIPT_DIR/../build/bin/rcc}"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v pdp1 >/dev/null 2>&1; then
    echo "pdp1 (open-simh) not found on PATH - install it (e.g. 'brew install open-simh')" >&2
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

for src in "$SCRIPT_DIR"/pdp1/asm/*.c; do
    name="$(basename "$src" .c)"
    lst="$tmpdir/$name.lst"
    if ! "$RCC" --target=pdp1 --format=list --out="$lst" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    words="$(grep -h '^// EXPECT_WORDS:' "$src" | sed 's#^// EXPECT_WORDS:##' | tr '\n' ' ')"
    if [ -z "$words" ]; then
        echo "FAIL asm/$name: no EXPECT_WORDS line"
        fail=1
        continue
    fi
    if ! result="$(python3 -I - "$lst" $words <<'PY'
import sys

listing = []
for line in open(sys.argv[1]):
    if not line.strip():
        break
    listing.append(int(line.split()[1], 8))
want = [int(w, 8) for w in sys.argv[2:]]
for at in range(len(listing) - len(want) + 1):
    if listing[at:at + len(want)] == want:
        print(f"{len(want)} words at {at:o}")
        sys.exit(0)
print(f"expected {len(want)} words not found in the {len(listing)}-word listing")
sys.exit(1)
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
    if ! "$RCC" --target=pdp1 --format=rim --out="$rim" "$src" >"$tmpdir/$name.log" 2>&1; then
        echo "FAIL asm/$name: rim compile error"
        sed 's/^/    /' "$tmpdir/$name.log"
        fail=1
        continue
    fi
    append="$(grep -h '^// PTR_APPEND:' "$src" | sed 's#^// PTR_APPEND: *##')"
    if [ -n "$append" ]; then
        python3 -I -c 'import sys; open(sys.argv[1], "ab").write(bytes(int(b, 16) for b in sys.argv[2:]))' "$rim" $append
    fi
    simfile="$tmpdir/$name.simh"
    outfile="$tmpdir/$name.out"
    punch="$tmpdir/$name.ptp"
    {
        grep -h '^// SIMH:' "$src" | sed 's#^// SIMH: *##'
        [ -n "$ptp" ] && echo "attach ptp $punch"
        echo "attach ptr $rim"
        echo "boot ptr"
        echo "$regs" | while read -r reg _; do [ -n "$reg" ] && echo "e $reg"; done
        [ -n "$ptp" ] && echo "detach ptp"
        echo "quit"
    } >"$simfile"
    run_with_timeout 10 bash -c "pdp1 '$simfile' </dev/null >'$outfile' 2>&1"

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
        echo "PASS asm/$name ($result; executed on open-simh pdp1)"
        passed=$((passed + 1))
    else
        fail=1
    fi
done

for src in "$SCRIPT_DIR"/pdp1/asm_errors/*.c; do
    name="$(basename "$src" .c)"
    out="$tmpdir/$name.rim"
    want="$(grep -m1 '^// EXPECT_ERROR:' "$src" | sed 's#^// EXPECT_ERROR: *##')"
    line="$(grep -m1 '^// EXPECT_ERROR_LINE:' "$src" | grep -oE '[0-9]+')"
    if "$RCC" --target=pdp1 --format=rim --out="$out" "$src" >"$tmpdir/$name.log" 2>&1; then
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
