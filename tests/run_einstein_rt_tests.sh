#!/usr/bin/env bash
# Exercises src/rt/einstein/einstein.c's public functions for real under a real, independent Z80
# core (`z80-python`, same package tests/run_msx_rt_tests.sh uses). Every primitive here reaches
# CP/M through `call 5` (the fixed BDOS entry address - see einstein.h's own header comment), so
# unlike a BIOS-call runtime there's no address to patch a stub at per function: this harness
# always patches address 5 itself, and records every register right before that patched stub
# executes - the exact moment a real BDOS would start reading the call's own C/DE/E operands.
# The stub itself (default a bare RET) then runs for real, so a function whose return value
# matters can instead be patched with a short "load the canned result, then RET" sequence, and
# the harness also records A/HL at the program's own `jp 0` exit (the point its CP/M-entry
# `ld hl, [ac]` instruction - see Z80LinkerFactory.cpp's makeZ80EinsteinLinker() - has already
# loaded main's return value into HL).
#
# Usage: tests/run_einstein_rt_tests.sh [path/to/rcc]

set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
RCC="$ROOT_DIR/build/bin/rcc"
for arg in "$@"; do
    case "$arg" in
        *) RCC="$arg" ;;
    esac
done
RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! python3 -c "import z80_python" >/dev/null 2>&1; then
    echo "z80-python not found - install it (e.g. 'pip install z80-python')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"

fail=0

# Runs one linked --target=z80-einstein --format=raw (.com) image, patching address 5 (BDOS entry)
# with `stub_hex` (default: a bare RET, 0xc9) before execution. Prints
# "b:c:d:e:h:l:mem0:mem1|reached(0/1)|a:h:l" - the first group is every register plus the two
# bytes at (DE) at the instant PC first reaches address 5 (before the stub runs); the second is
# A/H/L once the program reaches its own `jp 0` exit (CP/M's warm-boot vector).
run_einstein() {
    # $1 = .com path, $2 = stub hex bytes (default c9 = RET)
    python3 - "$1" "${2:-c9}" <<'PY'
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()
stub = bytes.fromhex(sys.argv[2])

base = 0x100
memory = bytearray(0x10000)
memory[base:base + len(data)] = data
memory[5:5 + len(stub)] = stub

call_regs = {"flag": False, "regs": None, "mem": None}


def tracer(cpu):
    if cpu.pc == 5 and not call_regs["flag"]:
        call_regs["flag"] = True
        de = (cpu.d << 8) | cpu.e
        call_regs["regs"] = (cpu.b, cpu.c, cpu.d, cpu.e, cpu.h, cpu.l)
        call_regs["mem"] = (memory[de], memory[(de + 1) & 0xFFFF])


cpu = Z80CPU(memory.__getitem__, memory.__setitem__)
cpu.pc = base
cpu.sp = 0xFF00
for _ in range(2_000_000):
    if cpu.pc == 0:
        break
    tracer(cpu)
    cpu.step()
else:
    sys.exit("simulator never reached the jp 0 exit (step limit exceeded)")

b, c, d, e, h, l = call_regs["regs"] if call_regs["regs"] else (0, 0, 0, 0, 0, 0)
m0, m1 = call_regs["mem"] if call_regs["mem"] else (0, 0)
sys.stdout.write(f"{b}:{c}:{d}:{e}:{h}:{l}:{m0}:{m1}|{1 if call_regs['flag'] else 0}|{cpu.a}:{cpu.h}:{cpu.l}")
PY
}

compile_link() {
    # $1 = main.c path, $2 = output .com path
    "$RCC" --target=z80-einstein --format=coff "$1" >/dev/null
    "$RCC" --link --target=z80-einstein --format=raw --out="$2" "build/$(basename "$1" .c).o" "$ROOT_DIR/src/rt/einstein/einstein.lib"
}

# $1 = description, $2 = .com path, $3 = stub hex (optional), $4 = expected call-time
# "reg=value" pairs (comma-separated; registers b/c/d/e/h/l/m0/m1), $5 = expected final
# "reg=value" pairs (registers a/h/l), both optional.
check() {
    local result callexp="${4:-}" finalexp="${5:-}"
    result="$(run_einstein "$2" "${3:-c9}")" || { echo "FAIL $1: $result"; fail=1; return; }
    local call reached final b c d e h l m0 m1 a fh fl ok=1
    IFS='|' read -r call reached final <<<"$result"
    if [ "$reached" != "1" ]; then
        echo "FAIL $1: BDOS entry (call 5) was never reached"
        fail=1
        return
    fi
    IFS=':' read -r b c d e h l m0 m1 <<<"$call"
    IFS=':' read -r a fh fl <<<"$final"
    local pair name expected actual
    for pair in ${callexp//,/ }; do
        name="${pair%%=*}"
        expected="${pair##*=}"
        case "$name" in
            b) actual="$b" ;; c) actual="$c" ;; d) actual="$d" ;; e) actual="$e" ;;
            h) actual="$h" ;; l) actual="$l" ;; m0) actual="$m0" ;; m1) actual="$m1" ;;
        esac
        if [ "$actual" != "$expected" ]; then
            echo "FAIL $1: register/mem $name was $actual, expected $expected (call regs: $call)"
            fail=1
            ok=0
        fi
    done
    for pair in ${finalexp//,/ }; do
        name="${pair%%=*}"
        expected="${pair##*=}"
        case "$name" in
            a) actual="$a" ;; h) actual="$fh" ;; l) actual="$fl" ;;
        esac
        if [ "$actual" != "$expected" ]; then
            echo "FAIL $1: final $name was $actual, expected $expected (final: $final)"
            fail=1
            ok=0
        fi
    done
    [ "$ok" -eq 1 ] && echo "PASS $1"
}

cp "$ROOT_DIR/src/rt/einstein/einstein.h" "$ROOT_DIR/src/rt/einstein/einstein.c" .

# --- Console I/O -----------------------------------------------------------

# einstein_putc('X') should load C=2 (console output) and E with the character.
cat >putc_main.c <<'EOF'
#include "einstein.h"
int main() {
    einstein_putc('X');
    return 0;
}
EOF
compile_link putc_main.c putc.com
check "einstein_putc loads C=2, E=char" putc.com "" "c=2,e=88"

# einstein_getc() should load C=1 (console input), and propagate BDOS's own A (here stubbed to
# return 65, 'A') as its own return value.
cat >getc_main.c <<'EOF'
#include "einstein.h"
int main() {
    return einstein_getc();
}
EOF
compile_link getc_main.c getc.com
check "einstein_getc loads C=1 and returns A" getc.com "3e41c9" "c=1" "l=65"

# einstein_print("HI$") should load C=9 (print string) and DE with the string's own address - the
# two bytes at (DE) should be 'H' (72), 'I' (73).
cat >print_main.c <<'EOF'
#include "einstein.h"
int main() {
    einstein_print("HI$");
    return 0;
}
EOF
compile_link print_main.c print.com
check "einstein_print loads C=9, DE=string address" print.com "" "c=9,m0=72,m1=73"

# --- System ------------------------------------------------------------------

# einstein_version() should load C=12 and return BDOS's own HL (here stubbed to 0x1234 = 4660) as
# its own unsigned int return value.
cat >version_main.c <<'EOF'
#include "einstein.h"
int main() {
    return einstein_version();
}
EOF
compile_link version_main.c version.com
check "einstein_version loads C=12 and returns HL" version.com "213412c9" "c=12" "h=18,l=52"

# einstein_warm_boot() should load C=0 (system reset) before the real `call 5`.
cat >warmboot_main.c <<'EOF'
#include "einstein.h"
int main() {
    einstein_warm_boot();
    return 0;
}
EOF
compile_link warmboot_main.c warmboot.com
check "einstein_warm_boot loads C=0" warmboot.com "" "c=0"

# --- Disk/file management ---------------------------------------------------

# einstein_select_disk(3) should load C=14 (select disk) and E with the drive number.
cat >select_main.c <<'EOF'
#include "einstein.h"
int main() {
    einstein_select_disk(3);
    return 0;
}
EOF
compile_link select_main.c select.com
check "einstein_select_disk loads C=14, E=drive" select.com "" "c=14,e=3"

# einstein_get_disk() should load C=25 (return current disk) and propagate A (stubbed to 2).
cat >getdisk_main.c <<'EOF'
#include "einstein.h"
int main() {
    return einstein_get_disk();
}
EOF
compile_link getdisk_main.c getdisk.com
check "einstein_get_disk loads C=25 and returns A" getdisk.com "3e02c9" "c=25" "l=2"

# --- File operations ---------------------------------------------------------

# einstein_open_file(&fcb) should load C=15 (open file) and DE with the FCB's own address - the
# first byte at (DE) should be the drive field this test sets to 7 before the call.
cat >open_main.c <<'EOF'
#include "einstein.h"
struct einstein_fcb fcb;
int main() {
    fcb.drive = 7;
    einstein_open_file(&fcb);
    return 0;
}
EOF
compile_link open_main.c open.com
check "einstein_open_file loads C=15, DE=&fcb" open.com "" "c=15,m0=7"

if [ "$fail" -ne 0 ]; then
    echo "einstein rt tests FAILED" >&2
    exit 1
fi
echo "all einstein rt tests passed"
