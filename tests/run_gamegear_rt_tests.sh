#!/usr/bin/env bash
# Tests src/rt/gamegear/gamegear.c and the z80-gamegear cartridge entry sequence on z80-python
# through tests/gamegear_sim.py, which starts a cartridge at $0000 and models the Game Gear's
# memory map (writes to ROM are ignored and counted), the VDP with its Game Gear CRAM, the
# SN76489, the stereo register, the Start/region port and the controller port.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the GameGearSim
# before the program starts, and an optional check(s, ret) run after it halts (by default ret
# must be 1). Every test also fails if the program wrote to ROM.
#
# Usage: tests/run_gamegear_rt_tests.sh [path/to/rcc]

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
cp "$ROOT_DIR/src/rt/gamegear/gamegear.h" "$ROOT_DIR/src/rt/gamegear/gamegear.c" .

fail=0
pass=0

if "$RCC" --target=z80-gamegear --format=coff --out=gamegear.o gamegear.c >gamegear.log 2>&1 \
    && [ ! -s gamegear.log ]; then
    echo "PASS gamegear_builds_without_warnings"
    pass=$((pass + 1))
else
    echo "FAIL gamegear_builds_without_warnings"
    sed 's/^/    /' gamegear.log
    fail=1
fi

cat >drive.py <<'PY'
import sys
sys.dont_write_bytecode = True
sys.path.insert(0, sys.argv[3])
from gamegear_sim import GameGearSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = GameGearSim(sys.argv[1], vblank_every=ns.get("VBLANK_EVERY", 0))
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
assert s.rom_writes == 0, "wrote to ROM %d times" % s.rom_writes
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME [EXTRA.o ...]: builds NAME.c, links it with gamegear.o (and any extra objects), and runs
# NAME.py's snippet on the result.
t() {
    local name="$1"
    shift
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=z80-gamegear --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=z80-gamegear --format=raw --out="$name.flat" "$name.o" "$@" gamegear.o >>"$name.log" 2>&1 \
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
    assert rom[0x66:0x68] == b"\xed\x45", "NMI handler isn't retn"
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
"$RCC" --target=z80-gamegear --format=coff --out=ram_other.o ram_other.c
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
if "$RCC" --target=z80-gamegear --format=coff --out=ram_too_big.o ram_too_big.c >ram_too_big.log 2>&1 \
    && ! "$RCC" --link --target=z80-gamegear --format=raw --out=ram_too_big.flat ram_too_big.o >>ram_too_big.log 2>&1 \
    && grep -q "Game Gear linker: .* bytes of RAM" ram_too_big.log && [ ! -e ram_too_big.flat ]; then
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
if "$RCC" --target=z80-gamegear --format=raw --out=ram_whole_program.flat ram_whole_program.c >ram_whole_program.log 2>&1 \
    && printf 'def check(s, ret):\n    assert ret == 27, ret\n' >ram_whole_program.py \
    && python3 drive.py ram_whole_program.flat ram_whole_program.py "$SCRIPT_DIR" >>ram_whole_program.log 2>&1; then
    echo "PASS ram_whole_program_compile"
    pass=$((pass + 1))
else
    echo "FAIL ram_whole_program_compile"
    sed 's/^/    /' ram_whole_program.log
    fail=1
fi

# The .gg image is the raw image padded, with the TMR SEGA header and the Game Gear region code.
"$RCC" --target=z80-gamegear --format=coff --out=gg_image.o ram_whole_program.c
if "$RCC" --link --target=z80-gamegear --format=gg --out=gg_image.gg gg_image.o >gg_image.log 2>&1 \
    && "$RCC" --link --target=z80-gamegear --format=raw --out=gg_image.flat gg_image.o >>gg_image.log 2>&1 \
    && python3 - gg_image.gg gg_image.flat >>gg_image.log 2>&1 <<'PY'
import sys
gg = open(sys.argv[1], "rb").read()
raw = open(sys.argv[2], "rb").read()
assert len(gg) == 8192, len(gg)
assert gg[:len(raw)] == raw
assert gg[0x1FF0:0x1FF8] == b"TMR SEGA"
assert gg[0x1FFF] == 0x6A, hex(gg[0x1FFF])
PY
then
    echo "PASS gg_format_image"
    pass=$((pass + 1))
else
    echo "FAIL gg_format_image"
    sed 's/^/    /' gg_image.log
    fail=1
fi

# Plain z80 keeps globals in the image, so it doesn't offer the Game Gear cartridge format.
"$RCC" --target=z80 --format=coff --out=plain.o ram_whole_program.c
if ! "$RCC" --link --target=z80 --base=0 --format=gg --out=plain.gg plain.o >plain.log 2>&1 \
    && [ ! -e plain.gg ]; then
    echo "PASS plain_z80_rejects_gg_format"
    pass=$((pass + 1))
else
    echo "FAIL plain_z80_rejects_gg_format"
    sed 's/^/    /' plain.log
    fail=1
fi

# --- VDP registers and VRAM --------------------------------------------------------

cat >vdp_reg.c <<'EOF'
#include "gamegear.h"
int main() {
    gg_vdp_write_reg(7, 9);
    gg_vdp_write_reg(10, 200);
    return gg_vdp_reg(7) == 9 && gg_vdp_reg(10) == 200 && gg_vdp_reg(11) == 0;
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
#include "gamegear.h"
unsigned char data[3] = {7, 8, 9};
int main() {
    unsigned char a;
    unsigned char b;
    gg_vdp_write(4096, &data, 3);
    gg_vdp_fill(4099, 170, 2);
    gg_vdp_set_read_address(4097);
    a = gg_vdp_read_byte();
    b = gg_vdp_read_byte();
    return a == 8 && b == 9 && gg_vdp_read_byte() == 170;
}
EOF
cat >vdp_write_read.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.vram[4096:4102]) == bytes([7, 8, 9, 170, 170, 0]), s.vram[4096:4102]
EOF
t vdp_write_read

cat >vdp_init.c <<'EOF'
#include "gamegear.h"
int main() {
    gg_vdp_init();
    return gg_vdp_reg(1) == 64;
}
EOF
cat >vdp_init.py <<'EOF'
def setup(s):
    for i in range(len(s.vram)):
        s.vram[i] = 0x33
    s.cram = [0xFFF] * 32
def check(s, ret):
    assert ret == 1, ret
    assert s.regs[0] & 4, "Mode 4 not selected"
    assert s.regs[1] & 64, "display not on"
    assert (s.regs[2] & 0x0E) << 10 == 0x3800, hex(s.regs[2])
    assert (s.regs[5] & 0x7E) << 7 == 0x3F00, hex(s.regs[5])
    assert s.regs[6] & 4 == 0, hex(s.regs[6])
    assert s.vram[0x3F00] == 0xD0, "sprite list not terminated"
    assert all(v == 0 for i, v in enumerate(s.vram) if i != 0x3F00), "VRAM not cleared"
    assert s.cram == [0] * 32, s.cram
EOF
t vdp_init

cat >vdp_display.c <<'EOF'
#include "gamegear.h"
int main() {
    gg_vdp_write_reg(1, 32);
    gg_vdp_sprite_size(1, 0);
    gg_vdp_display(1);
    if (gg_vdp_reg(1) != 98) return 0;
    gg_vdp_sprite_size(0, 1);
    gg_vdp_display(0);
    return gg_vdp_reg(1) == 33;
}
EOF
t vdp_display

cat >vdp_scroll.c <<'EOF'
#include "gamegear.h"
int main() {
    gg_vdp_set_scroll(17, 200);
    gg_vdp_set_backdrop(19);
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

# --- Palette ---------------------------------------------------------------------------

cat >palette.c <<'EOF'
#include "gamegear.h"
int main() {
    gg_vdp_set_color(0, gg_rgb(15, 0, 0));
    gg_vdp_set_color(17, gg_rgb(1, 2, 3));
    gg_vdp_set_color(31, 4095);
    return gg_rgb(10, 11, 12) == 3258;
}
EOF
cat >palette.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cram[0] == 0x00F, hex(s.cram[0])
    assert s.cram[17] == 0x321, hex(s.cram[17])
    assert s.cram[31] == 0xFFF, hex(s.cram[31])
    assert s.cram[1] == 0 and s.cram[16] == 0
EOF
t palette

cat >cram_address.c <<'EOF'
#include "gamegear.h"
int main() {
    gg_vdp_set_cram_address(10);
    gg_vdp_write_byte(52);
    gg_vdp_write_byte(18);
    return 1;
}
EOF
cat >cram_address.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cram[5] == 0x234, hex(s.cram[5])
    assert s.port_writes[:2] == [(0xBF, 10), (0xBF, 0xC0)], s.port_writes[:2]
EOF
t cram_address

# --- Tiles and sprites -----------------------------------------------------------------

cat >tiles.c <<'EOF'
#include "gamegear.h"
unsigned char pattern[32];
int main() {
    unsigned char i;
    i = 0;
    while (i < 32) {
        pattern[i] = i + 1;
        i = i + 1;
    }
    gg_vdp_init();
    gg_vdp_set_tile_pattern(300, &pattern);
    gg_vdp_set_tile(5, 3, 300 | GG_TILE_HFLIP | GG_TILE_PALETTE1);
    gg_vdp_set_tile(31, 27, 1 | GG_TILE_PRIORITY | GG_TILE_VFLIP);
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
#include "gamegear.h"
int main() {
    gg_vdp_init();
    gg_sprite_set(0, 100, 50, 7);
    gg_sprite_set(63, 255, 1, 200);
    gg_sprite_end(1);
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
#include "gamegear.h"
int main() {
    gg_wait_frames(3);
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
#include "gamegear.h"
int main() {
    unsigned char first;
    first = gg_vdp_status();
    return first == 224 && gg_vdp_status() == 0;
}
EOF
cat >status.py <<'EOF'
def setup(s):
    s.status = 0xE0
EOF
t status

cat >counters.c <<'EOF'
#include "gamegear.h"
int main() {
    return gg_vdp_vcount() == 192 && gg_vdp_hcount() == 77;
}
EOF
cat >counters.py <<'EOF'
def setup(s):
    s.vcount = 192
    s.hcount = 77
EOF
t counters

# --- Controllers and system ------------------------------------------------------------

cat >start_raw.c <<'EOF'
#include "gamegear.h"
int main() { return gg_in_start(); }
EOF
cat >start_raw.py <<'EOF'
def setup(s):
    s.start_port = 0x7F
def check(s, ret):
    assert ret == 0x7F, ret
EOF
t start_raw

cat >ctrl_raw.c <<'EOF'
#include "gamegear.h"
int main() { return gg_in_ctrl_a() == 173 && gg_in_ctrl_b() == 94; }
EOF
cat >ctrl_raw.py <<'EOF'
def setup(s):
    s.ctrl_a = 173
    s.ctrl_b = 94
EOF
t ctrl_raw

cat >buttons_pressed.c <<'EOF'
#include "gamegear.h"
int main() { return gg_read_buttons() == (GG_UP | GG_RIGHT | GG_BUTTON2 | GG_START); }
EOF
cat >buttons_pressed.py <<'EOF'
def setup(s):
    s.ctrl_a = 0xFF & ~(1 | 8 | 32)
    s.start_port = 0x40
EOF
t buttons_pressed

cat >buttons_released.c <<'EOF'
#include "gamegear.h"
int main() { return gg_read_buttons() == GG_LEFT; }
EOF
cat >buttons_released.py <<'EOF'
def setup(s):
    s.ctrl_a = 0x3F & ~4
    s.start_port = 0xC0
EOF
t buttons_released

cat >region_japan.c <<'EOF'
#include "gamegear.h"
int main() { return gg_is_japanese(); }
EOF
cat >region_japan.py <<'EOF'
def setup(s):
    s.start_port = 0x80
EOF
t region_japan

cat >region_export.c <<'EOF'
#include "gamegear.h"
int main() { return gg_is_japanese() == 0; }
EOF
cat >region_export.py <<'EOF'
def setup(s):
    s.start_port = 0xC0
EOF
t region_export

# --- Sound -----------------------------------------------------------------------------

cat >sound_tone.c <<'EOF'
#include "gamegear.h"
int main() {
    gg_sound_tone(0, 254);
    gg_sound_tone(2, 1023);
    gg_sound_volume(0, 3);
    gg_sound_volume(2, 0);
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
#include "gamegear.h"
int main() {
    return gg_sound_period(440) == 254 && gg_sound_period(1000) == 111 && gg_sound_period(50) == 1023 &&
           gg_sound_period(0) == 1023;
}
EOF
t sound_period

cat >sound_noise.c <<'EOF'
#include "gamegear.h"
int main() {
    gg_sound_noise(GG_NOISE_WHITE, 2);
    gg_sound_volume(3, 5);
    if (gg_sound_period(3) != 1023) return 0;
    gg_sound_noise(GG_NOISE_PERIODIC, GG_NOISE_RATE_TONE2);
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
#include "gamegear.h"
int main() {
    gg_sound_volume(0, 0);
    gg_sound_volume(1, 1);
    gg_sound_volume(3, 2);
    gg_sound_off();
    gg_out_sound(159);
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

cat >stereo.c <<'EOF'
#include "gamegear.h"
int main() {
    gg_sound_stereo(240);
    if (gg_vdp_reg(0) != 0) return 0;
    gg_sound_stereo(33);
    return 1;
}
EOF
cat >stereo.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.stereo == 33, s.stereo
    assert [w for w in s.port_writes if w[0] == 6] == [(6, 240), (6, 33)], s.port_writes
EOF
t stereo

echo "$pass passed"
if [ "$fail" -ne 0 ]; then
    echo "gamegear rt tests FAILED" >&2
    exit 1
fi
echo "all gamegear rt tests passed"
