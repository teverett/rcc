#!/usr/bin/env bash
# Exercises src/rt/mtx/mtx.c's public functions for real under a real, independent Z80 core
# (`z80-python`, same package tests/run_sordm5_rt_tests.sh uses) - mtx.c reaches hardware
# entirely through IN/OUT, the same shape those harnesses already cover, so this reuses their
# synthetic-hardware approach rather than inventing a new one. Port numbers come from
# src/rt/mtx/mtx.h's own header comment (taken from the MEMU emulator's own source, since there
# is no Memotech-published technical reference bundled with this project to cross-check them
# against).
#
# Usage: tests/run_mtx_rt_tests.sh [path/to/rcc]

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

run_z80() {
    # $1 = .flat path (linked at $4000), $2 = sense1 value, $3 = sense2 value
    # prints "VRAM=<hex>|WRITES=<port>:<value>,...|READS=<port>,..."
    python3 - "$1" "${2:-255}" "${3:-255}" <<'PY'
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()
base = 0x4000
sense1_value = int(sys.argv[2])
sense2_value = int(sys.argv[3])

memory = bytearray(0x10000)
memory[base:base + len(data)] = data

vram = bytearray(0x4000)
state = {"addr": 0, "latch": None}
writes = []
reads = []


def read_port(port):
    port &= 0xFF
    reads.append(port)
    if port == 0x01:
        val = vram[state["addr"] & 0x3FFF]
        state["addr"] = (state["addr"] + 1) & 0x3FFF
        return val
    if port == 0x05:
        return sense1_value
    if port == 0x06:
        return sense2_value
    return 0xFF


def write_port(port, value):
    port &= 0xFF
    writes.append((port, value))
    if port == 0x01:
        vram[state["addr"] & 0x3FFF] = value
        state["addr"] = (state["addr"] + 1) & 0x3FFF
    elif port == 0x02:
        if state["latch"] is None:
            state["latch"] = value
        else:
            lo, hi = state["latch"], value
            state["latch"] = None
            if not (hi & 0x80):
                state["addr"] = (lo | ((hi & 0x3F) << 8)) & 0x3FFF


cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=read_port, write_port=write_port)
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")

sys.stdout.write(vram.hex() + "|" + ",".join(f"{p}:{v}" for p, v in writes) + "|" + ",".join(str(r) for r in reads))
PY
}

cp "$ROOT_DIR/src/rt/mtx/mtx.h" "$ROOT_DIR/src/rt/mtx/mtx.c" .
"$RCC" --target=z80-mtx --format=coff mtx.c >/dev/null

# mtx_vdp_write_reg(7, 241) writes the data byte, then the register ORed with $80 - two ordered
# VDP control-port ($02) writes, nothing else.
cat >reg_main.c <<'EOF'
#include "mtx.h"
int main() {
    mtx_vdp_write_reg(7, 241);
    return 0;
}
EOF
"$RCC" --target=z80-mtx --format=coff reg_main.c >/dev/null
"$RCC" --link --target=z80-mtx --format=raw --out=reg.flat build/reg_main.o build/mtx.o
result="$(run_z80 "$PWD/reg.flat")" || { echo "FAIL mtx_vdp_write_reg: $result"; fail=1; }
IFS='|' read -r _ writes _ <<<"$result"
if [ "$writes" != "2:241,2:135" ]; then
    echo "FAIL mtx_vdp_write_reg: writes were '$writes', expected '2:241,2:135' (241, then reg 7|0x80=135 on port 2=\$02)"
    fail=1
else
    echo "PASS mtx_vdp_write_reg writes data then register|0x80 on the control port"
fi

# mtx_vdp_set_write_address(0x2000) followed by two mtx_vdp_write_byte() calls should land both
# bytes at VRAM $2000/$2001, auto-incrementing, through the VDP data port ($01).
cat >vram_main.c <<'EOF'
#include "mtx.h"
int main() {
    mtx_vdp_set_write_address(8192);
    mtx_vdp_write_byte(1);
    mtx_vdp_write_byte(2);
    return 0;
}
EOF
"$RCC" --target=z80-mtx --format=coff vram_main.c >/dev/null
"$RCC" --link --target=z80-mtx --format=raw --out=vram.flat build/vram_main.o build/mtx.o
result="$(run_z80 "$PWD/vram.flat")" || { echo "FAIL mtx vram write: $result"; fail=1; }
IFS='|' read -r vram_hex _ _ <<<"$result"
python3 - "$vram_hex" <<'PY' || fail=1
import sys
vram = bytes.fromhex(sys.argv[1])
assert vram[0x2000] == 1 and vram[0x2001] == 2, "the two writes should land at $2000/$2001 in order"
assert vram[0x1FFF] == 0 and vram[0x2002] == 0, "neighboring VRAM should be untouched"
print("PASS mtx_vdp_set_write_address/mtx_vdp_write_byte auto-increment correctly")
PY

# mtx_kbd_set_drive() issues exactly one OUT to port $05; mtx_kbd_sense1()/mtx_kbd_sense2() read
# back ports $05/$06 raw and undecoded.
cat >kbd_main.c <<'EOF'
#include "mtx.h"
unsigned char g_sense1;
unsigned char g_sense2;
int main() {
    mtx_kbd_set_drive(254);
    g_sense1 = mtx_kbd_sense1();
    g_sense2 = mtx_kbd_sense2();
    mtx_vdp_write_byte(g_sense1);
    mtx_vdp_write_byte(g_sense2);
    return 0;
}
EOF
"$RCC" --target=z80-mtx --format=coff kbd_main.c >/dev/null
"$RCC" --link --target=z80-mtx --format=raw --out=kbd.flat build/kbd_main.o build/mtx.o
result="$(run_z80 "$PWD/kbd.flat" 200 99)" || { echo "FAIL mtx keyboard read: $result"; fail=1; }
IFS='|' read -r vram_hex writes reads <<<"$result"
python3 - "$vram_hex" "$writes" "$reads" <<'PY' || fail=1
import sys
vram = bytes.fromhex(sys.argv[1])
writes = sys.argv[2]
reads = [int(r) for r in sys.argv[3].split(",") if r]
assert vram[0] == 200, f"mtx_kbd_sense1() should return the raw port $05 byte (200), got {vram[0]}"
assert vram[1] == 99, f"mtx_kbd_sense2() should return the raw port $06 byte (99), got {vram[1]}"
assert "5:254" in writes, "mtx_kbd_set_drive(254) should write 254 to port 5 ($05)"
assert 5 in reads, "mtx_kbd_sense1() should read port 5 ($05)"
assert 6 in reads, "mtx_kbd_sense2() should read port 6 ($06)"
print("PASS mtx_kbd_set_drive/mtx_kbd_sense1/mtx_kbd_sense2 use the raw ports")
PY

# mtx_out_sound() writes exactly one byte to the SN76489A's own port ($06), nothing else.
cat >sound_main.c <<'EOF'
#include "mtx.h"
int main() {
    mtx_out_sound(159);
    return 0;
}
EOF
"$RCC" --target=z80-mtx --format=coff sound_main.c >/dev/null
"$RCC" --link --target=z80-mtx --format=raw --out=sound.flat build/sound_main.o build/mtx.o
result="$(run_z80 "$PWD/sound.flat")" || { echo "FAIL mtx_out_sound: $result"; fail=1; }
IFS='|' read -r _ writes _ <<<"$result"
if [ "$writes" != "6:159" ]; then
    echo "FAIL mtx_out_sound: writes were '$writes', expected '6:159'"
    fail=1
else
    echo "PASS mtx_out_sound writes the SN76489A's own port"
fi

if [ "$fail" -ne 0 ]; then
    echo "mtx rt tests FAILED" >&2
    exit 1
fi
echo "all mtx rt tests passed"
