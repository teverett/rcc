#!/usr/bin/env bash
# Tests src/rt/sms/sms.c and the z80-sms cartridge entry sequence on z80-python through
# tests/sms_sim.py, which starts a cartridge at $0000 and models the Master System's memory map
# (writes to ROM are ignored and counted), the VDP with its 32-byte CRAM, the SN76489, the I/O
# control port and TH lines, the controller ports and the Pause button's NMI.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the SmsSim
# before the program starts, and an optional check(s, ret) run after it halts (by default ret
# must be 1). Every test also fails if the program wrote to ROM.
#
# Usage: tests/run_sms_rt_tests.sh [path/to/rcc]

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
cp "$ROOT_DIR/src/rt/sms/sms.h" "$ROOT_DIR/src/rt/sms/sms.c" .

fail=0
pass=0

if "$RCC" --target=z80-sms --format=coff --out=sms.o sms.c >sms.log 2>&1 \
    && [ ! -s sms.log ]; then
    echo "PASS sms_builds_without_warnings"
    pass=$((pass + 1))
else
    echo "FAIL sms_builds_without_warnings"
    sed 's/^/    /' sms.log
    fail=1
fi

cat >drive.py <<'PY'
import sys
sys.dont_write_bytecode = True
sys.path.insert(0, sys.argv[3])
from sms_sim import SmsSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = SmsSim(sys.argv[1], vblank_every=ns.get("VBLANK_EVERY", 0), pause_at=ns.get("PAUSE_AT", ()))
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
assert s.rom_writes == 0, "wrote to ROM %d times" % s.rom_writes
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME [EXTRA.o ...]: builds NAME.c, links it with sms.o (and any extra objects), and runs
# NAME.py's snippet on the result.
t() {
    local name="$1"
    shift
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=z80-sms --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=z80-sms --format=raw --out="$name.flat" "$name.o" "$@" sms.o >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        sed 's/^/    /' "$name.log"
        fail=1
    fi
}

# --- Entry sequence and RAM placement --------------------------------------------------

cat >entry_layout.c <<'EOF'
int main() { return 1; }
EOF
cat >entry_layout.py <<'EOF'
def check(s, ret):
    rom = s.rom
    assert ret == 1, ret
    assert rom[0:3] == b"\xf3\xed\x56", "entry doesn't start with di; im 1"
    assert rom[0x38:0x3F] == b"\xf5\xdb\xbf\xf1\xfb\xed\x4d", "IM 1 handler isn't push af/in a,($bf)/pop af/ei/reti"
    # push af; ld a,($c000); inc a; ld ($c000),a; pop af; retn - the Pause counter is the first RAM cell
    assert rom[0x66:0x71] == b"\xf5\x3a\x00\xc0\x3c\x32\x00\xc0\xf1\xed\x45", rom[0x66:0x71].hex()
    assert s.cpu.sp == 0xDFF0, hex(s.cpu.sp)
EOF
t entry_layout

cat >ram_globals.c <<'EOF'
int counter = 40;
char letters[4] = {65, 66, 67, 0};
int zeroed;
int main() {
    counter = counter + 2;
    letters[1] = letters[1] + 1;
    zeroed = zeroed + 1;
    return counter == 42 && letters[1] == 67 && letters[2] == 67 && zeroed == 1;
}
EOF
cat >ram_globals.py <<'EOF'
def setup(s):
    for i in range(len(s.ram)):
        s.ram[i] = 0x55
def check(s, ret):
    assert ret == 1, ret
    assert s.ram[0x1000] == 0, "RAM wasn't cleared at start"
EOF
t ram_globals

cat >ram_wide_math.c <<'EOF'
long big = 100000;
int main() {
    long q;
    int i;
    int r;
    q = big * 7 / 3;
    i = 1000;
    r = i % 7 + (i << (i & 3)) / 9;
    return q == 233333 && r == 117;
}
EOF
t ram_wide_math

cat >ram_other.c <<'EOF'
int other_value = 30;
int other_bump() { other_value = other_value + 5; return other_value; }
EOF
"$RCC" --target=z80-sms --format=coff --out=ram_other.o ram_other.c
cat >ram_two_objects.c <<'EOF'
extern int other_value;
int other_bump();
int mine = 7;
int main() {
    other_bump();
    return other_value + mine == 42;
}
EOF
t ram_two_objects ram_other.o

cat >ram_too_big.c <<'EOF'
char big[7200];
int main() { big[0] = 1; return big[0]; }
EOF
if "$RCC" --target=z80-sms --format=coff --out=ram_too_big.o ram_too_big.c >ram_too_big.log 2>&1 \
    && ! "$RCC" --link --target=z80-sms --format=raw --out=ram_too_big.flat ram_too_big.o >>ram_too_big.log 2>&1 \
    && grep -q "Master System linker: .* bytes of RAM" ram_too_big.log && [ ! -e ram_too_big.flat ]; then
    echo "PASS ram_overflow_is_a_link_error"
    pass=$((pass + 1))
else
    echo "FAIL ram_overflow_is_a_link_error"
    sed 's/^/    /' ram_too_big.log
    fail=1
fi

cat >ram_whole_program.c <<'EOF'
int seed = 9;
int main() { seed = seed * 3; return seed; }
EOF
if "$RCC" --target=z80-sms --format=raw --out=ram_whole_program.flat ram_whole_program.c >ram_whole_program.log 2>&1 \
    && printf 'def check(s, ret):\n    assert ret == 27, ret\n' >ram_whole_program.py \
    && python3 drive.py ram_whole_program.flat ram_whole_program.py "$SCRIPT_DIR" >>ram_whole_program.log 2>&1; then
    echo "PASS ram_whole_program_compile"
    pass=$((pass + 1))
else
    echo "FAIL ram_whole_program_compile"
    sed 's/^/    /' ram_whole_program.log
    fail=1
fi

# A whole-program compile emits the same entry sequence, Pause counter included.
printf '#include "sms.c"\nint main() { return sms_pause_pressed() + 5; }\n' >pause_whole_program.c
if "$RCC" --target=z80-sms --format=raw --out=pause_whole_program.flat pause_whole_program.c >pause_whole_program.log 2>&1 \
    && printf 'PAUSE_AT = (100,)\ndef check(s, ret):\n    assert ret == 6, ret\n' >pause_whole_program.py \
    && python3 drive.py pause_whole_program.flat pause_whole_program.py "$SCRIPT_DIR" >>pause_whole_program.log 2>&1; then
    echo "PASS pause_whole_program_compile"
    pass=$((pass + 1))
else
    echo "FAIL pause_whole_program_compile"
    sed 's/^/    /' pause_whole_program.log
    fail=1
fi

# The .sms image is the raw image padded, with the TMR SEGA header and the SMS Export region code.
"$RCC" --target=z80-sms --format=coff --out=sms_image.o ram_whole_program.c
if "$RCC" --link --target=z80-sms --format=sms --out=sms_image.sms sms_image.o >sms_image.log 2>&1 \
    && "$RCC" --link --target=z80-sms --format=raw --out=sms_image.flat sms_image.o >>sms_image.log 2>&1 \
    && python3 - sms_image.sms sms_image.flat >>sms_image.log 2>&1 <<'PY'
import sys
img = open(sys.argv[1], "rb").read()
raw = open(sys.argv[2], "rb").read()
assert len(img) == 8192, len(img)
assert img[:len(raw)] == raw
assert img[0x1FF0:0x1FF8] == b"TMR SEGA"
assert img[0x1FFF] == 0x4A, hex(img[0x1FFF])
PY
then
    echo "PASS sms_format_image"
    pass=$((pass + 1))
else
    echo "FAIL sms_format_image"
    sed 's/^/    /' sms_image.log
    fail=1
fi

# Plain z80 keeps globals in the image, so it doesn't offer the Master System cartridge format.
"$RCC" --target=z80 --format=coff --out=plain.o ram_whole_program.c
if ! "$RCC" --link --target=z80 --base=0 --format=sms --out=plain.sms plain.o >plain.log 2>&1 \
    && [ ! -e plain.sms ]; then
    echo "PASS plain_z80_rejects_sms_format"
    pass=$((pass + 1))
else
    echo "FAIL plain_z80_rejects_sms_format"
    sed 's/^/    /' plain.log
    fail=1
fi

# --- VDP registers and VRAM --------------------------------------------------------

cat >vdp_reg.c <<'EOF'
#include "sms.h"
int main() {
    sms_vdp_write_reg(7, 9);
    sms_vdp_write_reg(10, 200);
    return sms_vdp_reg(7) == 9 && sms_vdp_reg(10) == 200 && sms_vdp_reg(11) == 0;
}
EOF
cat >vdp_reg.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.regs[7] == 9 and s.regs[10] == 200, s.regs
    assert s.port_writes == [(0xBF, 9), (0xBF, 0x87), (0xBF, 200), (0xBF, 0x8A)], s.port_writes
EOF
t vdp_reg

cat >vdp_write_read.c <<'EOF'
#include "sms.h"
unsigned char data[3] = {7, 8, 9};
int main() {
    unsigned char a;
    unsigned char b;
    sms_vdp_write(4096, &data, 3);
    sms_vdp_fill(4099, 170, 2);
    sms_vdp_set_read_address(4097);
    a = sms_vdp_read_byte();
    b = sms_vdp_read_byte();
    return a == 8 && b == 9 && sms_vdp_read_byte() == 170;
}
EOF
cat >vdp_write_read.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.vram[4096:4102]) == bytes([7, 8, 9, 170, 170, 0]), s.vram[4096:4102]
EOF
t vdp_write_read

cat >vdp_init.c <<'EOF'
#include "sms.h"
int main() {
    sms_vdp_init();
    return sms_vdp_reg(1) == 64;
}
EOF
cat >vdp_init.py <<'EOF'
def setup(s):
    for i in range(len(s.vram)):
        s.vram[i] = 0x33
    s.cram = bytearray([0x3F] * 32)
def check(s, ret):
    assert ret == 1, ret
    assert s.regs[0] & 4, "Mode 4 not selected"
    assert s.regs[1] & 64, "display not on"
    assert (s.regs[2] & 0x0E) << 10 == 0x3800, hex(s.regs[2])
    assert (s.regs[5] & 0x7E) << 7 == 0x3F00, hex(s.regs[5])
    assert s.regs[6] & 4 == 0, hex(s.regs[6])
    assert s.vram[0x3F00] == 0xD0, "sprite list not terminated"
    assert all(v == 0 for i, v in enumerate(s.vram) if i != 0x3F00), "VRAM not cleared"
    assert s.cram == bytearray(32), list(s.cram)
EOF
t vdp_init

cat >vdp_display.c <<'EOF'
#include "sms.h"
int main() {
    sms_vdp_write_reg(1, 32);
    sms_vdp_sprite_size(1, 0);
    sms_vdp_display(1);
    if (sms_vdp_reg(1) != 98) return 0;
    sms_vdp_sprite_size(0, 1);
    sms_vdp_display(0);
    return sms_vdp_reg(1) == 33;
}
EOF
t vdp_display

cat >vdp_scroll.c <<'EOF'
#include "sms.h"
int main() {
    sms_vdp_set_scroll(17, 200);
    sms_vdp_set_backdrop(19);
    return 1;
}
EOF
cat >vdp_scroll.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.regs[8] == 17 and s.regs[9] == 200, s.regs
    assert s.regs[7] == 3, s.regs[7]
EOF
t vdp_scroll

cat >left_column.c <<'EOF'
#include "sms.h"
int main() {
    sms_vdp_write_reg(0, 4);
    sms_vdp_blank_left_column(1);
    if (sms_vdp_reg(0) != 36) return 0;
    sms_vdp_blank_left_column(0);
    return sms_vdp_reg(0) == 4;
}
EOF
cat >left_column.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.regs[0] == 4, s.regs[0]
    assert [v for p, v in s.port_writes if p == 0xBF] == [4, 0x80, 36, 0x80, 4, 0x80], s.port_writes
EOF
t left_column

# --- Palette ---------------------------------------------------------------------------

cat >palette.c <<'EOF'
#include "sms.h"
int main() {
    sms_vdp_set_color(0, sms_rgb(3, 0, 0));
    sms_vdp_set_color(17, sms_rgb(1, 2, 3));
    sms_vdp_set_color(31, 255);
    return sms_rgb(2, 1, 3) == 54 && sms_rgb(7, 7, 7) == 63;
}
EOF
cat >palette.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cram[0] == 0x03, hex(s.cram[0])
    assert s.cram[17] == 0x39, hex(s.cram[17])
    assert s.cram[31] == 0x3F, hex(s.cram[31])
    assert s.cram[1] == 0 and s.cram[16] == 0 and s.cram[18] == 0
EOF
t palette

cat >cram_address.c <<'EOF'
#include "sms.h"
int main() {
    sms_vdp_set_cram_address(37);
    sms_vdp_write_byte(12);
    sms_vdp_write_byte(48);
    return 1;
}
EOF
cat >cram_address.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cram[5] == 12 and s.cram[6] == 48, list(s.cram)
    assert s.port_writes[:2] == [(0xBF, 5), (0xBF, 0xC0)], s.port_writes[:2]
EOF
t cram_address

# --- Tiles and sprites -----------------------------------------------------------------

cat >tiles.c <<'EOF'
#include "sms.h"
unsigned char pattern[32];
int main() {
    unsigned char i;
    i = 0;
    while (i < 32) {
        pattern[i] = i + 1;
        i = i + 1;
    }
    sms_vdp_init();
    sms_vdp_set_tile_pattern(300, &pattern);
    sms_vdp_set_tile(5, 3, 300 | SMS_TILE_HFLIP | SMS_TILE_PALETTE1);
    sms_vdp_set_tile(31, 27, 1 | SMS_TILE_PRIORITY | SMS_TILE_VFLIP);
    return 1;
}
EOF
cat >tiles.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.vram[300 * 32:301 * 32]) == bytes(range(1, 33))
    assert s.name_entry(5, 3) == 300 | 0x200 | 0x800, hex(s.name_entry(5, 3))
    assert s.name_entry(31, 27) == 1 | 0x1000 | 0x400, hex(s.name_entry(31, 27))
    assert s.name_entry(4, 3) == 0
EOF
t tiles

cat >sprites.c <<'EOF'
#include "sms.h"
int main() {
    sms_vdp_init();
    sms_sprite_set(0, 100, 50, 7);
    sms_sprite_set(63, 255, 1, 200);
    sms_sprite_end(1);
    return 1;
}
EOF
cat >sprites.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.sprite(0) == (50, 100, 7), s.sprite(0)
    assert s.sprite(63) == (1, 255, 200), s.sprite(63)
    assert s.sprite(1)[0] == 0xD0, s.sprite(1)
EOF
t sprites

# --- Timing and counters ---------------------------------------------------------------

cat >vblank.c <<'EOF'
#include "sms.h"
int main() {
    sms_wait_frames(3);
    return 1;
}
EOF
cat >vblank.py <<'EOF'
VBLANK_EVERY = 4
def check(s, ret):
    assert ret == 1, ret
    assert s.status_reads == 12, s.status_reads
EOF
t vblank

cat >status.c <<'EOF'
#include "sms.h"
int main() {
    unsigned char first;
    first = sms_vdp_status();
    return first == 224 && sms_vdp_status() == 0;
}
EOF
cat >status.py <<'EOF'
def setup(s):
    s.status = 0xE0
EOF
t status

cat >counters.c <<'EOF'
#include "sms.h"
int main() {
    return sms_vdp_vcount() == 192 && sms_vdp_hcount() == 77;
}
EOF
cat >counters.py <<'EOF'
def setup(s):
    s.vcount = 192
    s.hcount = 77
EOF
t counters

# --- Controllers and system ------------------------------------------------------------

cat >ctrl_raw.c <<'EOF'
#include "sms.h"
int main() { return sms_in_ctrl_a() == 173 && sms_in_ctrl_b() == 0xDE; }
EOF
cat >ctrl_raw.py <<'EOF'
def setup(s):
    s.ctrl_a = 173
    s.ctrl_b = 0x1E
EOF
t ctrl_raw

cat >buttons_pressed.c <<'EOF'
#include "sms.h"
int main() { return sms_read_buttons() == (SMS_UP | SMS_RIGHT | SMS_BUTTON2); }
EOF
cat >buttons_pressed.py <<'EOF'
def setup(s):
    s.ctrl_a = 0xFF & ~(1 | 8 | 32)
EOF
t buttons_pressed

cat >buttons_ignore_pad2.c <<'EOF'
#include "sms.h"
int main() { return sms_read_buttons() == SMS_LEFT; }
EOF
cat >buttons_ignore_pad2.py <<'EOF'
def setup(s):
    s.ctrl_a = 0x3F & ~4
EOF
t buttons_ignore_pad2

cat >buttons2_pressed.c <<'EOF'
#include "sms.h"
int main() { return sms_read_buttons2() == (SMS_DOWN | SMS_LEFT | SMS_BUTTON1); }
EOF
cat >buttons2_pressed.py <<'EOF'
def setup(s):
    s.ctrl_a = 0xFF & ~0x80 & ~1
    s.ctrl_b = 0xFF & ~(1 | 4)
EOF
t buttons2_pressed

cat >buttons2_mixed.c <<'EOF'
#include "sms.h"
int main() { return sms_read_buttons2() == (SMS_UP | SMS_RIGHT | SMS_BUTTON2); }
EOF
cat >buttons2_mixed.py <<'EOF'
def setup(s):
    s.ctrl_a = 0xFF & ~0x40 & ~0x3F
    s.ctrl_b = 0xFF & ~(2 | 8) & ~16
EOF
t buttons2_mixed

cat >reset_held.c <<'EOF'
#include "sms.h"
int main() { return sms_reset_pressed(); }
EOF
cat >reset_held.py <<'EOF'
def setup(s):
    s.ctrl_b = 0xFF & ~16
EOF
t reset_held

cat >reset_released.c <<'EOF'
#include "sms.h"
int main() { return sms_reset_pressed() == 0; }
EOF
cat >reset_released.py <<'EOF'
def setup(s):
    s.ctrl_b = 0xEF | 16
EOF
t reset_released

cat >pause_none.c <<'EOF'
#include "sms.h"
int main() { return sms_pause_pressed() == 0 && sms_pause_pressed() == 0; }
EOF
t pause_none

cat >pause_press.c <<'EOF'
#include "sms.h"
int counter;
int main() {
    unsigned int i;
    unsigned char presses;
    presses = 0;
    i = 0;
    while (i < 400) {
        counter = counter + 1;
        if (sms_pause_pressed()) presses = presses + 1;
        i = i + 1;
    }
    return presses == 2 && counter == 400 && sms_pause_pressed() == 0;
}
EOF
cat >pause_press.py <<'EOF'
PAUSE_AT = (3000, 9000)
def check(s, ret):
    assert ret == 1, ret
    assert s.ram[0] == 2, s.ram[0]
EOF
t pause_press

cat >region_export.c <<'EOF'
#include "sms.h"
int main() { return sms_is_japanese() == 0; }
EOF
cat >region_export.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [v for p, v in s.port_writes if p == 0x3F] == [0xF5, 0x55, 0xFF], s.port_writes
    assert s.io_control == 0xFF
EOF
t region_export

cat >region_japan.c <<'EOF'
#include "sms.h"
int main() { return sms_is_japanese(); }
EOF
cat >region_japan.py <<'EOF'
def setup(s):
    s.japanese = True
def check(s, ret):
    assert ret == 1, ret
    assert s.io_control == 0xFF
EOF
t region_japan

cat >io_control.c <<'EOF'
#include "sms.h"
int main() {
    sms_io_control(0x55);
    if ((sms_in_ctrl_b() & 192) != 0) return 0;
    sms_io_control(0x85);
    return (sms_in_ctrl_b() & 192) == 128;
}
EOF
cat >io_control.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.io_control == 0x85, hex(s.io_control)
EOF
t io_control

# --- Sound -----------------------------------------------------------------------------

cat >sound_tone.c <<'EOF'
#include "sms.h"
int main() {
    sms_sound_tone(0, 254);
    sms_sound_tone(2, 1023);
    sms_sound_volume(0, 3);
    sms_sound_volume(2, 0);
    return 1;
}
EOF
cat >sound_tone.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.tone == [254, 0, 1023], s.tone
    assert s.attenuation == [3, 15, 0, 15], s.attenuation
    assert s.sound_log[:2] == [0x8E, 0x0F], s.sound_log
EOF
t sound_tone

cat >sound_period.c <<'EOF'
#include "sms.h"
int main() {
    return sms_sound_period(440) == 254 && sms_sound_period(1000) == 111 && sms_sound_period(50) == 1023 &&
           sms_sound_period(0) == 1023;
}
EOF
t sound_period

cat >sound_noise.c <<'EOF'
#include "sms.h"
int main() {
    sms_sound_noise(SMS_NOISE_WHITE, 2);
    sms_sound_volume(3, 5);
    if (sms_sound_period(3) != 1023) return 0;
    sms_sound_noise(SMS_NOISE_PERIODIC, SMS_NOISE_RATE_TONE2);
    return 1;
}
EOF
cat >sound_noise.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.noise == 3, s.noise
    assert s.attenuation[3] == 5, s.attenuation
    assert s.sound_log == [0xE6, 0xF5, 0xE3], s.sound_log
EOF
t sound_noise

cat >sound_off.c <<'EOF'
#include "sms.h"
int main() {
    sms_sound_volume(0, 0);
    sms_sound_volume(1, 1);
    sms_sound_volume(3, 2);
    sms_sound_off();
    sms_out_sound(159);
    return 1;
}
EOF
cat >sound_off.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.attenuation == [15, 15, 15, 15], s.attenuation
    assert s.sound_log[-1] == 159, s.sound_log
EOF
t sound_off

echo "$pass passed"
if [ "$fail" -ne 0 ]; then
    echo "sms rt tests FAILED" >&2
    exit 1
fi
echo "all sms rt tests passed"
