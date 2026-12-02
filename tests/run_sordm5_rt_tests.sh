#!/usr/bin/env bash
# Exercises src/rt/sordm5/sordm5.c's public functions for real under a real, independent Z80
# core (`z80-python`, same package tests/run_sms_rt_tests.sh/run_coleco_rt_tests.sh use) -
# sordm5.c reaches hardware entirely through IN/OUT, the same shape those harnesses already
# cover, so this reuses their synthetic-hardware approach rather than inventing a new one. One
# real difference from those harnesses: sordm5_keyboard_row() reaches its port through IN A,(C)
# (BC on the address bus), not IN A,(n)/OUT (n),A's own upper-A-on-the-bus quirk, so this masks
# the full 16-bit port value down to 8 bits too (B is explicitly cleared by sordm5.c itself, but
# this harness doesn't rely on that - a real M5 port decoder only ever looks at the low 8 bits
# either way).
#
# Usage: tests/run_sordm5_rt_tests.sh [path/to/rcc]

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
    # $1 = .flat path (linked at $2000), $2 = keyboard row 0 value, $3 = joystick port value
    # prints "VRAM=<hex>|WRITES=<port>:<value>,...|READS=<port>,..."
    python3 - "$1" "${2:-255}" "${3:-255}" <<'PY'
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()
row0_value = int(sys.argv[2])
joy_value = int(sys.argv[3])

base = 0x2000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data

vram = bytearray(0x4000)
state = {"addr": 0, "latch": None}
writes = []
reads = []


def read_port(port):
    port &= 0xFF
    reads.append(port)
    if port == 0x10:
        val = vram[state["addr"] & 0x3FFF]
        state["addr"] = (state["addr"] + 1) & 0x3FFF
        return val
    if port == 0x30:
        return row0_value
    if port == 0x37:
        return joy_value
    return 0xFF


def write_port(port, value):
    port &= 0xFF
    writes.append((port, value))
    if port == 0x10:
        vram[state["addr"] & 0x3FFF] = value
        state["addr"] = (state["addr"] + 1) & 0x3FFF
    elif port == 0x11:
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

cp "$ROOT_DIR/src/rt/sordm5/sordm5.h" "$ROOT_DIR/src/rt/sordm5/sordm5.c" .
"$RCC" --target=z80-sordm5 --format=coff sordm5.c >/dev/null

# sordm5_vdp_write_reg(7, 241) writes the data byte, then the register ORed with $80 - two
# ordered VDP control-port ($11) writes, nothing else.
cat >reg_main.c <<'EOF'
#include "sordm5.h"
int main() {
    sordm5_vdp_write_reg(7, 241);
    return 0;
}
EOF
"$RCC" --target=z80-sordm5 --format=coff reg_main.c >/dev/null
"$RCC" --link --target=z80-sordm5 --format=raw --out=reg.flat build/reg_main.o build/sordm5.o
result="$(run_z80 "$PWD/reg.flat")" || { echo "FAIL sordm5_vdp_write_reg: $result"; fail=1; }
IFS='|' read -r _ writes _ <<<"$result"
if [ "$writes" != "17:241,17:135" ]; then
    echo "FAIL sordm5_vdp_write_reg: writes were '$writes', expected '17:241,17:135' (241, then reg 7|0x80=135 on port 17=\$11)"
    fail=1
else
    echo "PASS sordm5_vdp_write_reg writes data then register|0x80 on the control port"
fi

# sordm5_vdp_set_write_address(0x2000) followed by two sordm5_vdp_write_byte() calls should land
# both bytes at VRAM $2000/$2001, auto-incrementing, through the VDP data port ($10).
cat >vram_main.c <<'EOF'
#include "sordm5.h"
int main() {
    sordm5_vdp_set_write_address(8192);
    sordm5_vdp_write_byte(1);
    sordm5_vdp_write_byte(2);
    return 0;
}
EOF
"$RCC" --target=z80-sordm5 --format=coff vram_main.c >/dev/null
"$RCC" --link --target=z80-sordm5 --format=raw --out=vram.flat build/vram_main.o build/sordm5.o
result="$(run_z80 "$PWD/vram.flat")" || { echo "FAIL sordm5 vram write: $result"; fail=1; }
IFS='|' read -r vram_hex _ _ <<<"$result"
python3 - "$vram_hex" <<'PY' || fail=1
import sys
vram = bytes.fromhex(sys.argv[1])
assert vram[0x2000] == 1 and vram[0x2001] == 2, "the two writes should land at $2000/$2001 in order"
assert vram[0x1FFF] == 0 and vram[0x2002] == 0, "neighboring VRAM should be untouched"
print("PASS sordm5_vdp_set_write_address/sordm5_vdp_write_byte auto-increment correctly")
PY

# sordm5_keyboard_row(0) should read port $30 (Y0) via IN A,(C), raw and undecoded;
# sordm5_joystick() should read port $37 the same way.
cat >kbd_main.c <<'EOF'
#include "sordm5.h"
unsigned char g_row0;
unsigned char g_joy;
int main() {
    g_row0 = sordm5_keyboard_row(0);
    g_joy = sordm5_joystick();
    sordm5_vdp_write_byte(g_row0);
    sordm5_vdp_write_byte(g_joy);
    return 0;
}
EOF
"$RCC" --target=z80-sordm5 --format=coff kbd_main.c >/dev/null
"$RCC" --link --target=z80-sordm5 --format=raw --out=kbd.flat build/kbd_main.o build/sordm5.o
result="$(run_z80 "$PWD/kbd.flat" 200 99)" || { echo "FAIL sordm5 keyboard/joystick read: $result"; fail=1; }
IFS='|' read -r vram_hex _ reads <<<"$result"
python3 - "$vram_hex" "$reads" <<'PY' || fail=1
import sys
vram = bytes.fromhex(sys.argv[1])
reads = [int(r) for r in sys.argv[2].split(",") if r]
assert vram[0] == 200, f"sordm5_keyboard_row(0) should return the raw port $30 byte (200), got {vram[0]}"
assert vram[1] == 99, f"sordm5_joystick() should return the raw port $37 byte (99), got {vram[1]}"
assert 48 in reads, "sordm5_keyboard_row(0) should read port 48 ($30, Y0)"
assert 55 in reads, "sordm5_joystick() should read port 55 ($37)"
print("PASS sordm5_keyboard_row/sordm5_joystick return the raw port bytes")
PY

# sordm5_out_sound() writes exactly one byte to the SN76489's own port ($20 = 32), nothing else.
cat >sound_main.c <<'EOF'
#include "sordm5.h"
int main() {
    sordm5_out_sound(159);
    return 0;
}
EOF
"$RCC" --target=z80-sordm5 --format=coff sound_main.c >/dev/null
"$RCC" --link --target=z80-sordm5 --format=raw --out=sound.flat build/sound_main.o build/sordm5.o
result="$(run_z80 "$PWD/sound.flat")" || { echo "FAIL sordm5_out_sound: $result"; fail=1; }
IFS='|' read -r _ writes _ <<<"$result"
if [ "$writes" != "32:159" ]; then
    echo "FAIL sordm5_out_sound: writes were '$writes', expected '32:159'"
    fail=1
else
    echo "PASS sordm5_out_sound writes the SN76489's own port"
fi

if [ "$fail" -ne 0 ]; then
    echo "sordm5 rt tests FAILED" >&2
    exit 1
fi
echo "all sordm5 rt tests passed"
