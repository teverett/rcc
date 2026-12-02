#!/usr/bin/env bash
# Tests src/rt/cpc/ on z80-python through tests/cpc_sim.py, which models the Amstrad CPC's
# upper-byte I/O decoding, the Gate Array's pens and mode/ROM register (with ROM overlays on
# reads), the 8255 PPI, the AY-3-8912's registers and the keyboard matrix behind its I/O port,
# and optionally the firmware's interrupt handler re-asserting its own mode/ROM byte. Also
# checks --format=amsdos wraps the same linked program.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the CpcSim before
# the program starts, and an optional check(s, ret) run after it halts (by default ret must be
# 1). `FIRMWARE_INTERRUPTS = True` in the snippet turns on the firmware interrupt model. Every
# test also fails on any I/O access that reaches a device other than the Gate Array or PPI.
#
# Usage: tests/run_cpc_rt_tests.sh [path/to/rcc]

set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
RCC="$ROOT_DIR/build/bin/rcc"
for arg in "$@"; do
    RCC="$arg"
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
cp "$ROOT_DIR/src/rt/cpc/cpc.h" "$ROOT_DIR/src/rt/cpc/cpc.c" .

fail=0
pass=0

if "$RCC" --target=z80 --format=coff --out=cpc.o cpc.c >cpc.log 2>&1 && [ ! -s cpc.log ]; then
    echo "PASS cpc_builds_without_warnings"
    pass=$((pass + 1))
else
    echo "FAIL cpc_builds_without_warnings"
    sed 's/^/    /' cpc.log
    fail=1
fi

cat >drive.py <<'PY'
import sys
sys.dont_write_bytecode = True
sys.path.insert(0, sys.argv[3])
from cpc_sim import CpcSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = CpcSim(sys.argv[1], firmware_interrupts=ns.get("FIRMWARE_INTERRUPTS", False))
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
assert not s.stray_io, "I/O reached the wrong device: %r" % s.stray_io[:8]
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME: builds NAME.c, links it with cpc.o, and runs NAME.py's snippet on the result.
t() {
    local name="$1"
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=z80 --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=z80 --format=raw --out="$name.flat" "$name.o" cpc.o >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        sed 's/^/    /' "$name.log"
        fail=1
    fi
}

# --- Gate Array ---------------------------------------------------------------------------

cat >pen_sets_pen_and_border.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_set_pen(3, 11);
    cpc_set_pen(16, 20);
    cpc_set_pen(0, 26);
    return 1;
}
EOF
cat >pen_sets_pen_and_border.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.pens[3] == 11 and s.pens[16] == 20 and s.pens[0] == 26, s.pens
    assert all(p >> 8 == 0x7F for p in s.ga_ports), [hex(p) for p in s.ga_ports]
    assert len(s.ga_ports) == 6, s.ga_ports
EOF
t pen_sets_pen_and_border

cat >pen_masks_color_to_five_bits.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_set_pen(5, 255);
    cpc_set_pen(20, 1);
    return 1;
}
EOF
cat >pen_masks_color_to_five_bits.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.pens[5] == 31, s.pens
    assert s.pens[16] == 1, s.pens
    assert not s.ram_config_writes, s.ram_config_writes
EOF
t pen_masks_color_to_five_bits

cat >mode_pages_out_both_roms.c <<'EOF'
#include "cpc.h"
int deep(int n) {
    if (n == 0) return 1;
    return deep(n - 1);
}
int main() {
    cpc_set_mode(0);
    return deep(5);
}
EOF
cat >mode_pages_out_both_roms.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.rom_config == 0x0C, hex(s.rom_config)
    assert s.mode == 0
EOF
t mode_pages_out_both_roms

cat >mode_2_and_mask.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_set_mode(2);
    if (1) {
        cpc_set_mode(6);
    }
    return 1;
}
EOF
cat >mode_2_and_mask.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.rom_config == 0x0E, hex(s.rom_config)
    assert all(p >> 8 == 0x7F for p in s.ga_ports)
EOF
t mode_2_and_mask

cat >mode_survives_firmware_interrupts.c <<'EOF'
#include "cpc.h"
int main() {
    unsigned int i;
    cpc_set_mode(2);
    i = 0;
    while (i < 2000) i = i + 1;
    return 1;
}
EOF
cat >mode_survives_firmware_interrupts.py <<'EOF'
FIRMWARE_INTERRUPTS = True
def check(s, ret):
    assert ret == 1, ret
    assert s.interrupts_taken >= 1, "no interrupt was taken before cpc_set_mode()"
    assert s.cpu.iff1 == 0, "interrupts still enabled"
    assert s.mode == 2, s.mode
EOF
t mode_survives_firmware_interrupts

cat >pen_disables_interrupts.c <<'EOF'
#include "cpc.h"
int main() {
    unsigned int i;
    i = 0;
    while (i < 2000) i = i + 1;
    cpc_set_pen(1, 6);
    i = 0;
    while (i < 2000) i = i + 1;
    return 1;
}
EOF
cat >pen_disables_interrupts.py <<'EOF'
FIRMWARE_INTERRUPTS = True
def check(s, ret):
    assert ret == 1, ret
    assert s.interrupts_taken >= 1
    assert s.cpu.iff1 == 0 and s.pens[1] == 6
    assert s.mode == 1, "firmware's own mode should be untouched"
EOF
t pen_disables_interrupts

# --- Screen ---------------------------------------------------------------------------------

cat >mode2_pixels.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_set_mode(2);
    cpc_cls();
    cpc_set_pixel(10, 20, 1);
    cpc_set_pixel(11, 20, 1);
    cpc_set_pixel(10, 20, 0);
    cpc_set_pixel(639, 151, 1);
    cpc_set_pixel(5, 152, 1);
    cpc_set_pixel(640, 0, 1);
    return 1;
}
EOF
cat >mode2_pixels.py <<'EOF'
def setup(s):
    for a in range(0xC000, 0xFE00):
        s.ram[a] = 0x5A
    s.ram[0xFE00] = 0x77
def check(s, ret):
    assert ret == 1, ret
    assert s.pixel(11, 20, 2) == 1 and s.pixel(10, 20, 2) == 0
    assert s.pixel(639, 151, 2) == 1
    assert s.ram[0xFE00] == 0x77, "cpc_cls() wrote past $FDFF"
    bits = sum(bin(b).count("1") for b in s.ram[0xC000:0xFE00])
    assert bits == 2, bits
EOF
t mode2_pixels

cat >mode1_pixels.c <<'EOF'
#include "cpc.h"
int main() {
    unsigned int x;
    cpc_set_mode(1);
    cpc_cls();
    x = 0;
    while (x < 8) {
        cpc_set_pixel_mode1(x + 100, 9, x & 3);
        x = x + 1;
    }
    cpc_set_pixel_mode1(319, 151, 3);
    cpc_set_pixel_mode1(101, 9, 2);
    cpc_set_pixel_mode1(320, 0, 3);
    cpc_set_pixel_mode1(0, 152, 3);
    return 1;
}
EOF
cat >mode1_pixels.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    got = [s.pixel(100 + x, 9, 1) for x in range(8)]
    assert got == [0, 2, 2, 3, 0, 1, 2, 3], got
    assert s.pixel(319, 151, 1) == 3
    assert s.pixel(99, 9, 1) == 0 and s.pixel(108, 9, 1) == 0
    assert s.ram[0xC000] == 0, "x >= 320 wasn't ignored"
    lit = sum(1 for b in s.ram[0xC000:0xFE00] if b)
    assert lit == 3, lit
EOF
t mode1_pixels

cat >mode0_pixels.c <<'EOF'
#include "cpc.h"
int main() {
    unsigned char x;
    cpc_set_mode(0);
    cpc_cls();
    x = 0;
    while (x < 16) {
        cpc_set_pixel_mode0(x + 40, 33, x);
        x = x + 1;
    }
    cpc_set_pixel_mode0(159, 151, 9);
    cpc_set_pixel_mode0(160, 0, 15);
    cpc_set_pixel_mode0(0, 200, 15);
    return 1;
}
EOF
cat >mode0_pixels.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    got = [s.pixel(40 + x, 33, 0) for x in range(16)]
    assert got == list(range(16)), got
    assert s.pixel(159, 151, 0) == 9
    assert s.pixel(39, 33, 0) == 0 and s.pixel(56, 33, 0) == 0
    assert s.ram[0xC000] == 0
    # Pen 1 at an even x is byte bit 7; pen 1 at an odd x is bit 6 (SOFT968 section 6.4).
    assert s.ram[s.line_addr(33) + 20] == 0x40, hex(s.ram[s.line_addr(33) + 20])
EOF
t mode0_pixels

cat >mode0_overwrites_only_its_pixel.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_set_mode(0);
    cpc_set_pixel_mode0(10, 0, 15);
    cpc_set_pixel_mode0(11, 0, 15);
    cpc_set_pixel_mode0(10, 0, 5);
    cpc_set_pixel_mode1(20, 8, 3);
    cpc_set_pixel_mode1(21, 8, 3);
    cpc_set_pixel_mode1(20, 8, 1);
    return 1;
}
EOF
cat >mode0_overwrites_only_its_pixel.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.pixel(10, 0, 0) == 5 and s.pixel(11, 0, 0) == 15
    assert s.pixel(20, 8, 1) == 1 and s.pixel(21, 8, 1) == 3
EOF
t mode0_overwrites_only_its_pixel

# --- Keyboard ---------------------------------------------------------------------------------

cat >key_row_reads_matrix_line.c <<'EOF'
#include "cpc.h"
int main() {
    if (cpc_key_row(5) != 128) return 2;
    if (cpc_key_row(8) != 4 + 1) return 3;
    if (cpc_key_row(0) != 0) return 4;
    if (cpc_key_row(10) != 0) return 5;
    return 1;
}
EOF
cat >key_row_reads_matrix_line.py <<'EOF'
def setup(s):
    s.press(47)  # space: line 5 bit 7
    s.press(66)  # ESC: line 8 bit 2
    s.press(64)  # 1: line 8 bit 0
def check(s, ret):
    assert ret == 1, ret
    assert s.keyboard_reads == 3, s.keyboard_reads
    assert s.ppi_control == 0x82, "PPI port A left as input: %x" % s.ppi_control
    assert s.port_c & 0xC0 == 0, "PSG left active"
    assert s.cpu.iff1 == 0
EOF
t key_row_reads_matrix_line

cat >key_pressed_by_firmware_number.c <<'EOF'
#include "cpc.h"
int main() {
    if (!cpc_key_pressed(CPC_KEY_SPACE)) return 2;
    if (cpc_key_pressed(CPC_KEY_ESC)) return 3;
    if (!cpc_key_pressed(CPC_KEY_JOY0_FIRE1)) return 4;
    if (!cpc_key_pressed(CPC_KEY_CURSOR_UP)) return 5;
    if (cpc_key_pressed(80)) return 6;
    if (cpc_key_pressed(CPC_KEY_CURSOR_RIGHT)) return 7;
    return 1;
}
EOF
cat >key_pressed_by_firmware_number.py <<'EOF'
def setup(s):
    s.press(47)
    s.press(77)
    s.press(0)
EOF
t key_pressed_by_firmware_number

cat >key_read_then_psg_write.c <<'EOF'
#include "cpc.h"
int main() {
    unsigned char row;
    row = cpc_key_row(2);
    cpc_psg_write(8, 12);
    if (row != 4) return 2;
    if (cpc_key_row(2) != 4) return 3;
    return 1;
}
EOF
cat >key_read_then_psg_write.py <<'EOF'
def setup(s):
    s.press(18)  # RETURN: line 2 bit 2
def check(s, ret):
    assert ret == 1, ret
    assert s.psg[8] == 12, s.psg
    assert s.psg_writes == [(8, 12)], s.psg_writes
EOF
t key_read_then_psg_write

# --- Sound ------------------------------------------------------------------------------------

cat >psg_write_sets_register.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_psg_write(0, 200);
    cpc_psg_write(13, 9);
    return 1;
}
EOF
cat >psg_write_sets_register.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.psg_writes == [(0, 200), (13, 9)], s.psg_writes
    assert s.port_c & 0xC0 == 0
EOF
t psg_write_sets_register

cat >psg_write_keeps_io_port_input.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_psg_write(7, 255);
    if (cpc_key_row(5) != 128) return 2;
    return 1;
}
EOF
cat >psg_write_keeps_io_port_input.py <<'EOF'
def setup(s):
    s.press(47)
def check(s, ret):
    assert ret == 1, ret
    assert s.psg[7] == 63, s.psg[7]
EOF
t psg_write_keeps_io_port_input

cat >psg_tone_period.c <<'EOF'
#include "cpc.h"
int main() {
    if (cpc_psg_tone_period(1000) != 62) return 2;
    if (cpc_psg_tone_period(440) != 142) return 3;
    if (cpc_psg_tone_period(10) != 4095) return 4;
    if (cpc_psg_tone_period(0) != 4095) return 5;
    if (cpc_psg_tone_period(65000u) != 1) return 6;
    if (cpc_psg_tone_period(62500u) != 1) return 7;
    return 1;
}
EOF
t psg_tone_period

cat >psg_tone_and_volume.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_psg_tone(1, 4660);
    cpc_psg_tone(2, 300);
    cpc_psg_tone(3, 1);
    cpc_psg_volume(0, 15);
    cpc_psg_volume(2, 18);
    cpc_psg_volume(3, 5);
    return 1;
}
EOF
cat >psg_tone_and_volume.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert (s.psg[2], s.psg[3]) == (0x34, 0x02), s.psg[2:4]
    assert (s.psg[4], s.psg[5]) == (300 & 255, 1), s.psg[4:6]
    assert s.psg[8] == 15 and s.psg[10] == 2 and s.psg[9] == 0, s.psg[8:11]
    assert len(s.psg_writes) == 6, s.psg_writes
EOF
t psg_tone_and_volume

cat >psg_noise_and_mixer.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_psg_noise(40);
    cpc_psg_mixer(5, 2);
    return 1;
}
EOF
cat >psg_noise_and_mixer.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.psg[6] == 8, s.psg[6]
    # tone on A and C (bits 0/2 clear), noise on B (bit 4 clear), I/O port bits 6-7 clear
    assert s.psg[7] == 0b00101010, bin(s.psg[7])
EOF
t psg_noise_and_mixer

cat >psg_mixer_all_off.c <<'EOF'
#include "cpc.h"
int main() {
    cpc_psg_mixer(0, 0);
    cpc_psg_mixer(255, 255);
    return 1;
}
EOF
cat >psg_mixer_all_off.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.psg_writes == [(7, 63), (7, 0)], s.psg_writes
EOF
t psg_mixer_all_off

# --- Memory placement -------------------------------------------------------------------------

cat >globals_live_in_loaded_ram.c <<'EOF'
#include "cpc.h"
int counter = 40;
unsigned char buf[4];
int main() {
    cpc_set_mode(1);
    counter = counter + 2;
    buf[3] = 7;
    if (counter != 42) return 2;
    if (buf[3] != 7) return 3;
    return 1;
}
EOF
cat >globals_live_in_loaded_ram.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.image_end <= 0xA67C, "image overlaps AMSDOS/firmware RAM: ends at %x" % s.image_end
    assert 42 in s.ram[0x8000:s.image_end], "counter isn't inside the loaded image"
EOF
t globals_live_in_loaded_ram

# --- --format=amsdos ----------------------------------------------------------------------------

if "$RCC" --link --target=z80 --format=amsdos --out=main.bin mode2_pixels.o cpc.o >amsdos.log 2>&1 \
    && python3 - "$PWD" >>amsdos.log 2>&1 <<'PY'
import sys
d = sys.argv[1] + "/"
flat = open(d + "mode2_pixels.flat", "rb").read()
bin_ = open(d + "main.bin", "rb").read()
assert len(bin_) == 128 + len(flat), (len(bin_), len(flat))
assert bin_[19] | (bin_[20] << 8) == len(flat)
assert bin_[21] | (bin_[22] << 8) == 0x8000
assert bin_[26] | (bin_[27] << 8) == 0x8000
assert sum(bin_[0:67]) & 0xFFFF == bin_[67] | (bin_[68] << 8)
assert bin_[128:] == flat
PY
then
    echo "PASS cpc_amsdos_format_matches_raw_link"
    pass=$((pass + 1))
else
    echo "FAIL cpc_amsdos_format_matches_raw_link"
    sed 's/^/    /' amsdos.log
    fail=1
fi

echo "$pass passed"
exit $fail
