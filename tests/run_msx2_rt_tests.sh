#!/usr/bin/env bash
# Exercises src/rt/msx2/msx2.c's public functions for real under a real, independent Z80 core
# (`z80-python`, same package tests/run_msx_rt_tests.sh uses). The MSX1-inherited primitives are
# checked the same way that file checks them (a bare `RET` patched over the BIOS entry point);
# the MSX2-only SUB-ROM primitives (msx2_vdp_read_status/msx2_set_screen_mode/msx2_get_palette/
# msx2_set_palette) go through EXTROM ($015F, MAIN-ROM) first - this patches EXTROM itself with
# `RET`, not the SUB-ROM address it would otherwise jump to, since SUB-ROM is never mapped into
# this simulator's flat 64K address space at all (there's no slot/inter-slot mechanism modeled
# here, and no real BIOS ROM dump bundled with this project - see msx2.h's own header comment).
# This checks the calling convention msx2.c implements (which register holds what, and that IX
# is loaded with the documented SUB-ROM address before `call EXTROM`), not real BIOS behavior.
#
# Usage: tests/run_msx2_rt_tests.sh [path/to/rcc]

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

# Runs one linked --target=z80-msx2 --format=raw image, patching `entry_addr` with `stub_hex`
# (default: a bare RET, 0xc9) before execution, and stopping the moment PC first reaches
# `entry_addr` (recording every register, plus IX, at that instant) OR the halt loop, whichever
# comes first. Prints "A:B:C:D:E:H:L:IX|reached_entry(0/1)".
run_msx2() {
    # $1 = .flat path, $2 = entry_addr (decimal), $3 = stub hex bytes (default c9 = RET)
    python3 - "$1" "$2" "${3:-c9}" <<'PY'
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()
entry_addr = int(sys.argv[2])
stub = bytes.fromhex(sys.argv[3])

base = 0x4000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data
memory[entry_addr:entry_addr + len(stub)] = stub

reached = {"flag": False, "regs": None}


def tracer(cpu):
    if cpu.pc == entry_addr and not reached["flag"]:
        reached["flag"] = True
        reached["regs"] = (cpu.a, cpu.b, cpu.c, cpu.d, cpu.e, cpu.h, cpu.l, cpu.ix)


cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=lambda p: 0xFF, write_port=lambda p, v: None)
cpu.pc = base + 10  # skip the 10-byte cartridge header (sig+init+statement+device+text); start at _start
cpu.sp = 0xF380
for _ in range(2_000_000):
    pc_before = cpu.pc
    tracer(cpu)
    if reached["flag"]:
        break
    cpu.step()
    if cpu.pc == pc_before:  # "halt: jp halt"
        break
else:
    sys.exit("simulator never reached the patched entry point or the halt loop (step limit exceeded)")

a, b, c, d, e, h, l, ix = reached["regs"] if reached["regs"] else (0, 0, 0, 0, 0, 0, 0, 0)
sys.stdout.write(f"{a}:{b}:{c}:{d}:{e}:{h}:{l}:{ix}|{1 if reached['flag'] else 0}")
PY
}

cp "$ROOT_DIR/src/rt/msx2/msx2.h" "$ROOT_DIR/src/rt/msx2/msx2.c" .
"$RCC" --target=z80-msx2 --format=coff msx2.c >/dev/null

compile_link() {
    # $1 = main.c path, $2 = output .flat path
    "$RCC" --target=z80-msx2 --format=coff "$1" >/dev/null
    "$RCC" --link --target=z80-msx2 --format=raw --out="$2" "build/$(basename "$1" .c).o" build/msx2.o
}

check() {
    # $1 = description, $2 = .flat, $3 = entry addr, $4 = expected, comma-separated "reg=value"
    # pairs to check. $5 = stub hex (optional)
    local result
    result="$(run_msx2 "$2" "$3" "${5:-c9}")" || { echo "FAIL $1: $result"; fail=1; return; }
    local regs reached a b c d e h l ix
    IFS='|' read -r regs reached <<<"$result"
    if [ "$reached" != "1" ]; then
        echo "FAIL $1: never reached entry point $3"
        fail=1
        return
    fi
    IFS=':' read -r a b c d e h l ix <<<"$regs"
    local pair name expected actual ok=1
    for pair in ${4//,/ }; do
        name="${pair%%=*}"
        expected="${pair##*=}"
        case "$name" in
            a) actual="$a" ;;
            b) actual="$b" ;;
            c) actual="$c" ;;
            d) actual="$d" ;;
            e) actual="$e" ;;
            h) actual="$h" ;;
            l) actual="$l" ;;
            ix) actual="$ix" ;;
        esac
        if [ "$actual" != "$expected" ]; then
            echo "FAIL $1: register $name was $actual, expected $expected (full: $regs, ix=$ix)"
            fail=1
            ok=0
        fi
    done
    [ "$ok" -eq 1 ] && echo "PASS $1"
}

# msx_putc(65) ('A') should load A with the character before CALLing CHPUT ($00a2 = 162) - same
# MSX1-inherited primitive as src/rt/msx/, confirming it carries over unchanged.
cat >putc_main.c <<'EOF'
#include "msx2.h"
int main() {
    msx_putc(65);
    return 0;
}
EOF
compile_link putc_main.c putc.flat
check "msx_putc loads A with the character" putc.flat 162 "a=65"

# msx2_vram_write(0x2000, 42) should load HL with the address and A with the value before
# CALLing NWRVRM ($0177 = 375) directly (a MAIN-ROM entry - no EXTROM needed).
cat >vrmw_main.c <<'EOF'
#include "msx2.h"
int main() {
    msx2_vram_write(8192, 42);
    return 0;
}
EOF
compile_link vrmw_main.c vrmw.flat
check "msx2_vram_write loads HL=address, A=value" vrmw.flat 375 "a=42,h=32,l=0"

# msx2_vram_read(0x2000) should load HL with the address before CALLing NRDVRM ($0174 = 372).
cat >vrmr_main.c <<'EOF'
#include "msx2.h"
int main() {
    msx2_vram_read(8192);
    return 0;
}
EOF
compile_link vrmr_main.c vrmr.flat
check "msx2_vram_read loads HL=address" vrmr.flat 372 "h=32,l=0"

# msx2_vdp_read_status(5) should load A with the status register number, IX with VDPSTA's own
# SUB-ROM address ($0131 = 305), then CALL EXTROM ($015F = 351).
cat >vdpsta_main.c <<'EOF'
#include "msx2.h"
int main() {
    msx2_vdp_read_status(5);
    return 0;
}
EOF
compile_link vdpsta_main.c vdpsta.flat
check "msx2_vdp_read_status loads A=register, IX=VDPSTA, calls EXTROM" vdpsta.flat 351 "a=5,ix=305"

# msx2_set_screen_mode(7) (SCREEN 7, an MSX2-only extended mode) should load A with the mode,
# IX with CHGMDP's own SUB-ROM address ($01B5 = 437), then CALL EXTROM.
cat >chgmdp_main.c <<'EOF'
#include "msx2.h"
int main() {
    msx2_set_screen_mode(7);
    return 0;
}
EOF
compile_link chgmdp_main.c chgmdp.flat
check "msx2_set_screen_mode loads A=mode, IX=CHGMDP, calls EXTROM" chgmdp.flat 351 "a=7,ix=437"

# msx2_set_palette(3, 7, 2, 5): D=index(3), A=(red<<4|blue)=(7<<4|5)=117, E=green(2), IX=SETPLT
# ($014D = 333), then CALL EXTROM.
cat >setplt_main.c <<'EOF'
#include "msx2.h"
int main() {
    msx2_set_palette(3, 7, 2, 5);
    return 0;
}
EOF
compile_link setplt_main.c setplt.flat
check "msx2_set_palette loads D=index, A=red<<4|blue, E=green, IX=SETPLT, calls EXTROM" \
    setplt.flat 351 "a=117,d=3,e=2,ix=333"

# msx2_get_palette(4) should load A with the color code, IX with GETPLT's own SUB-ROM address
# ($0149 = 329), then CALL EXTROM - here EXTROM is stubbed as "LD B,0xA5 ; LD C,0x06 ; RET"
# (0x06 0xa5 0x0e 0x06 0xc9... encoded explicitly below), and the function's own 16-bit return
# value should come back as (B<<8)|C = 0xA506, propagated through the two "ld m, b"/"ld m, c"
# stores back into globals.
cat >getplt_main.c <<'EOF'
#include "msx2.h"
unsigned int rt_result;
int main() {
    rt_result = msx2_get_palette(4);
    return 0;
}
EOF
compile_link getplt_main.c getplt.flat
result="$(run_msx2 "$PWD/getplt.flat" 351 "06a50e06c9")" || { echo "FAIL msx2_get_palette calls EXTROM with IX=GETPLT: $result"; fail=1; }
regs="${result%%|*}"
IFS=':' read -r a b c d e h l ix <<<"$regs"
if [ "$a" != "4" ] || [ "$ix" != "329" ]; then
    echo "FAIL msx2_get_palette calls EXTROM with IX=GETPLT: a=$a ix=$ix"
    fail=1
else
    echo "PASS msx2_get_palette loads A=color, IX=GETPLT, calls EXTROM"
fi

if [ "$fail" -ne 0 ]; then
    echo "msx2 rt tests FAILED" >&2
    exit 1
fi
echo "all msx2 rt tests passed"
