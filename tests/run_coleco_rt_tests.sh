#!/usr/bin/env bash
# Tests src/rt/coleco/ (coleco.c, coleco_video.c, coleco_input.c, coleco_sound.c) and the
# z80-coleco cartridge entry sequence on z80-python through tests/coleco_sim.py, which starts a
# cartridge through its START_GAME pointer and models the ColecoVision's memory map (writes to
# ROM are ignored and counted), the TMS9928A VDP, the SN76489 and both controllers.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the ColecoSim
# before the program starts, and an optional check(s, ret) run after it halts (by default ret
# must be 1). Every test also fails if the program wrote to ROM.
#
# Usage: tests/run_coleco_rt_tests.sh [path/to/rcc]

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

LIB_DIR="$ROOT_DIR/src/rt/coleco"
LIBS="coleco coleco_video coleco_input coleco_sound"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$LIB_DIR"/*.h "$LIB_DIR"/*.c .

fail=0
pass=0

for lib in $LIBS; do
    if "$RCC" --target=z80-coleco --format=coff --out="$lib.o" "$lib.c" >"$lib.log" 2>&1 \
        && [ ! -s "$lib.log" ]; then
        echo "PASS ${lib}_builds_without_warnings"
        pass=$((pass + 1))
    else
        echo "FAIL ${lib}_builds_without_warnings"
        sed 's/^/    /' "$lib.log"
        fail=1
    fi
done

cat >drive.py <<'PY'
import sys
sys.dont_write_bytecode = True
sys.path.insert(0, sys.argv[3])
from coleco_sim import ColecoSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = ColecoSim(sys.argv[1], vblank_every=ns.get("VBLANK_EVERY", 0))
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
assert s.rom_writes == 0, "wrote to ROM %d times" % s.rom_writes
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME [EXTRA.o ...]: builds NAME.c, links it with every library object (and any extra
# objects), and runs NAME.py's snippet on the result.
t() {
    local name="$1"
    shift
    [ -f "$name.py" ] || : >"$name.py"
    local objs=""
    for lib in $LIBS; do objs="$objs $lib.o"; done
    # shellcheck disable=SC2086
    if "$RCC" --target=z80-coleco --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=z80-coleco --format=raw --out="$name.flat" "$name.o" "$@" $objs >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        sed 's/^/    /' "$name.log"
        fail=1
    fi
}

# --- Cartridge header and RAM placement --------------------------------------------------

cat >header_layout.c <<'EOF'
int main() { return 1; }
EOF
cat >header_layout.py <<'EOF'
def check(s, ret):
    rom = s.rom
    assert ret == 1, ret
    assert rom[0x8000:0x8002] == b"\xaa\x55", rom[0x8000:0x8002]
    start = rom[0x800A] | rom[0x800B] << 8
    assert start == 0x8024 + len(b"RCC/C PROGRAM/2026"), hex(start)
    assert rom[0x8021:0x8023] == b"\xed\x45", "NMI soft vector isn't retn"
    assert rom[0x801E:0x8020] == b"\xed\x4d", "IRQ soft vector isn't reti"
    for v in range(0x800C, 0x801E, 3):
        assert rom[v] == 0xC9, "RST soft vector at %x isn't ret" % v
    assert bytes(rom[0x8024:0x8036]) == b"RCC/C PROGRAM/2026"
    assert s.cpu.sp == 0x7400, hex(s.cpu.sp)
EOF
t header_layout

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
    assert s.ram[0:2] != b"\x55\x55", "RAM wasn't cleared at start"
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
"$RCC" --target=z80-coleco --format=coff --out=ram_other.o ram_other.c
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
char big[800];
int main() { big[0] = 1; return big[0]; }
EOF
if "$RCC" --target=z80-coleco --format=coff --out=ram_too_big.o ram_too_big.c >ram_too_big.log 2>&1 \
    && ! "$RCC" --link --target=z80-coleco --format=raw --out=ram_too_big.flat ram_too_big.o >>ram_too_big.log 2>&1 \
    && grep -q "bytes of RAM" ram_too_big.log; then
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
if "$RCC" --target=z80-coleco --format=raw --out=ram_whole_program.flat ram_whole_program.c >ram_whole_program.log 2>&1 \
    && printf 'def check(s, ret):\n    assert ret == 27, ret\n' >ram_whole_program.py \
    && python3 drive.py ram_whole_program.flat ram_whole_program.py "$SCRIPT_DIR" >>ram_whole_program.log 2>&1; then
    echo "PASS ram_whole_program_compile"
    pass=$((pass + 1))
else
    echo "FAIL ram_whole_program_compile"
    sed 's/^/    /' ram_whole_program.log
    fail=1
fi

# --- Text --------------------------------------------------------------------------

cat >cls.c <<'EOF'
#include "coleco.h"
int main() { coleco_cls(); return 1; }
EOF
cat >cls.py <<'EOF'
def check(s, ret):
    assert s.vram[0x1800:0x1B00] == b" " * 768
    assert s.vram[:0x1800] == bytes(0x1800) and s.vram[0x1B00:] == bytes(0x4000 - 0x1B00)
EOF
t cls

cat >puts.c <<'EOF'
#include "coleco.h"
int main() { coleco_cls(); coleco_puts(2, 10, "HI!"); coleco_puts(23, 30, "AB"); return 1; }
EOF
cat >puts.py <<'EOF'
def check(s, ret):
    s.regs[2] = 6
    assert s.text_row(2) == b" " * 10 + b"HI!" + b" " * 19
    assert s.text_row(23) == b" " * 30 + b"AB"
EOF
t puts

cat >putc.c <<'EOF'
#include "coleco.h"
int main() { coleco_cls(); coleco_putc(5, 7, 'X'); coleco_putc(0, 0, 'Y'); return 1; }
EOF
cat >putc.py <<'EOF'
def check(s, ret):
    nt = s.vram[0x1800:0x1B00]
    assert nt[5 * 32 + 7] == ord("X") and nt[0] == ord("Y")
    assert nt.count(b" ") == 766
EOF
t putc

# --- VDP registers and VRAM ------------------------------------------------------------

cat >init_text.c <<'EOF'
#include "coleco.h"
int main() { coleco_vdp_init_text_mode(); return coleco_vdp_reg1(); }
EOF
cat >init_text.py <<'EOF'
def setup(s):
    s.vram[0x1800:0x1B00] = b"Q" * 768
    s.vram[0x0000:0x0008] = b"\x01" * 8
def check(s, ret):
    assert s.regs == [0, 0xC0, 6, 0x80, 0, 0x36, 7, 1], s.regs
    assert s.vram[0x2000:0x2020] == b"\xf0" * 32
    assert s.vram[0x2020] == 0
    assert s.vram[0x1800:0x1B00] == b"Q" * 768, "init touched the name table"
    assert s.vram[0:8] == b"\x01" * 8, "init touched the font"
    assert ret == 0xC0, ret
EOF
t init_text

cat >display.c <<'EOF'
#include "coleco.h"
int main() {
    unsigned char on;
    coleco_display_on();
    on = coleco_vdp_reg1();
    coleco_sprite_size(1, 1);
    coleco_display_off();
    return on == 192 && coleco_vdp_reg1() == 131;
}
EOF
cat >display.py <<'EOF'
def check(s, ret):
    assert ret == 1
    assert s.regs[1] == 0x83, hex(s.regs[1])
EOF
t display

cat >backdrop.c <<'EOF'
#include "coleco.h"
int main() { coleco_set_backdrop(COLECO_DARK_BLUE + 32); return 1; }
EOF
cat >backdrop.py <<'EOF'
def check(s, ret):
    assert s.regs[7] == 4, s.regs[7]
EOF
t backdrop

cat >wait_frame.c <<'EOF'
#include "coleco.h"
int main() { coleco_vdp_wait_frame(); coleco_vdp_wait_frame(); return 1; }
EOF
cat >wait_frame.py <<'EOF'
VBLANK_EVERY = 5
def check(s, ret):
    assert s.status_reads == 10, s.status_reads
    assert s.status & 0x80 == 0, "status read didn't clear the frame flag"
EOF
t wait_frame

cat >vram_block.c <<'EOF'
#include "coleco.h"
unsigned char src[5] = {9, 8, 7, 6, 5};
unsigned char back[5];
int main() {
    coleco_vdp_write(12345, &src, 5);
    coleco_vdp_fill(1000, 170, 300);
    coleco_vdp_read(12345, &back, 5);
    return back[0] == 9 && back[4] == 5 && coleco_vdp_read_byte() == 0;
}
EOF
cat >vram_block.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vram[12345:12350] == bytes([9, 8, 7, 6, 5])
    assert s.vram[1000:1300] == b"\xaa" * 300 and s.vram[999] == 0 and s.vram[1300] == 0
EOF
t vram_block

cat >tile_colors.c <<'EOF'
#include "coleco.h"
unsigned char smile[8] = {60, 66, 165, 129, 165, 153, 66, 60};
int main() {
    coleco_set_tile_colors(4, COLECO_LIGHT_YELLOW, COLECO_DARK_BLUE);
    coleco_set_tile_colors(31 + 32, COLECO_WHITE + 16, COLECO_BLACK);
    coleco_set_tile_pattern(200, &smile);
    coleco_set_tile_pattern(0, &smile);
    return 1;
}
EOF
cat >tile_colors.py <<'EOF'
def check(s, ret):
    assert s.vram[0x2004] == 0xB4, hex(s.vram[0x2004])
    assert s.vram[0x201F] == 0xF1, hex(s.vram[0x201F])
    assert s.vram[0x2000:0x2004] == bytes(4)
    smile = bytes([60, 66, 165, 129, 165, 153, 66, 60])
    assert s.vram[200 * 8:201 * 8] == smile and s.vram[0:8] == smile
    assert s.vram[8:200 * 8] == bytes(199 * 8)
EOF
t tile_colors

# --- Sprites ----------------------------------------------------------------------

cat >sprites.c <<'EOF'
#include "coleco.h"
int main() {
    coleco_sprite_set(0, 100, 50, 4, COLECO_LIGHT_RED);
    coleco_sprite_set(31, 3, 191, 255, COLECO_CYAN + COLECO_SPRITE_EARLY_CLOCK + 16);
    coleco_sprite_move(0, 101, 60);
    coleco_sprite_end(1);
    return 1;
}
EOF
cat >sprites.py <<'EOF'
def check(s, ret):
    s.regs[5] = 0x36
    assert s.sprite(0) == (60, 101, 4, 9), s.sprite(0)
    assert s.sprite(31) == (191, 3, 255, 0x87), s.sprite(31)
    assert s.sprite(1)[0] == 208, s.sprite(1)
    assert s.vram[0x1B04 + 1:0x1B7C] == bytes(0x1B7C - 0x1B05)
EOF
t sprites

cat >sprite_patterns.c <<'EOF'
#include "coleco.h"
unsigned char ship[32] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
                          17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32};
int main() {
    coleco_sprite_pattern(4, &ship, 32);
    coleco_sprite_pattern(255, &ship, 8);
    coleco_sprite_size(1, 0);
    return coleco_vdp_reg1();
}
EOF
cat >sprite_patterns.py <<'EOF'
def check(s, ret):
    assert s.vram[0x3800 + 32:0x3800 + 64] == bytes(range(1, 33))
    assert s.vram[0x3800 + 255 * 8:0x4000] == bytes(range(1, 9))
    assert s.vram[0x3800:0x3820] == bytes(32)
    assert ret == 0x82 and s.regs[1] == 0x82, (ret, s.regs[1])
EOF
t sprite_patterns

# --- Graphics Mode II bitmap ---------------------------------------------------------------

cat >bitmap_init.c <<'EOF'
#include "coleco.h"
int main() { coleco_vdp_init_bitmap_mode(COLECO_WHITE, COLECO_DARK_BLUE); return 1; }
EOF
cat >bitmap_init.py <<'EOF'
def setup(s):
    s.vram[0:0x1800] = b"\xff" * 0x1800
def check(s, ret):
    assert s.regs == [2, 0xC0, 6, 0xFF, 3, 0x36, 7, 4], s.regs
    assert s.vram[0x1800:0x1B00] == bytes(range(256)) * 3
    assert s.vram[0:0x1800] == bytes(0x1800)
    assert s.vram[0x2000:0x3800] == b"\xf4" * 0x1800
EOF
t bitmap_init

cat >bitmap_plot.c <<'EOF'
#include "coleco.h"
int main() {
    unsigned char before;
    coleco_vdp_init_bitmap_mode(COLECO_WHITE, COLECO_BLACK);
    coleco_plot(0, 0, COLECO_LIGHT_RED);
    coleco_plot(255, 191, COLECO_CYAN);
    coleco_plot(10, 77, COLECO_WHITE);
    coleco_plot(11, 77, COLECO_WHITE);
    coleco_plot(5, 192, COLECO_WHITE);
    before = coleco_point(11, 77);
    coleco_unplot(11, 77);
    return before && coleco_point(10, 77) && !coleco_point(11, 77) && coleco_point(255, 191) && !coleco_point(1, 0);
}
EOF
cat >bitmap_plot.py <<'EOF'
def off(x, y):
    return (y // 8) * 256 + (x // 8) * 8 + y % 8
def check(s, ret):
    assert ret == 1, ret
    assert s.vram[off(0, 0)] == 0x80 and s.vram[0x2000 + off(0, 0)] == 0x91
    assert s.vram[off(255, 191)] == 0x01 and s.vram[0x2000 + off(255, 191)] == 0x71
    assert s.vram[off(10, 77)] == 0x20, hex(s.vram[off(10, 77)])
    lit = sum(bin(b).count("1") for b in s.vram[0:0x1800])
    assert lit == 3, lit
EOF
t bitmap_plot

# --- Controllers -------------------------------------------------------------------

cat >joystick.c <<'EOF'
#include "coleco.h"
int main() { return coleco_joystick(0) + 256 * coleco_joystick(1); }
EOF
cat >joystick.py <<'EOF'
def setup(s):
    s.controllers[0].directions = {"up"}
    s.controllers[0].fire = True
    s.controllers[1].directions = {"left", "down"}
def check(s, ret):
    assert ret == 0x41 + 256 * 0x0C, hex(ret)
    assert not s.keypad_mode
EOF
t joystick

cat >joystick_idle.c <<'EOF'
#include "coleco.h"
int main() { return coleco_joystick(0) == 0 && coleco_joystick(1) == 0 && coleco_controller_read(0) == 127; }
EOF
t joystick_idle

for key in 0 1 2 3 4 5 6 7 8 9 '*' '#'; do
    case "$key" in
        '*') want=10; tag=star ;;
        '#') want=11; tag=pound ;;
        *) want="$key"; tag="$key" ;;
    esac
    cat >"keypad_$tag.c" <<EOF
#include "coleco.h"
int main() { return coleco_keypad(1) == $want && coleco_keypad(0) == COLECO_KEY_NONE; }
EOF
    cat >"keypad_$tag.py" <<EOF
def setup(s):
    s.controllers[1].key = "$key"
def check(s, ret):
    assert ret == 1, ret
    assert not s.keypad_mode, "left the controllers in keypad mode"
EOF
    t "keypad_$tag"
done

cat >fire2.c <<'EOF'
#include "coleco.h"
int main() { return coleco_fire2(0) && !coleco_fire2(1) && coleco_joystick(0) == 0; }
EOF
cat >fire2.py <<'EOF'
def setup(s):
    s.controllers[0].arm = True
EOF
t fire2

# --- Sound -----------------------------------------------------------------------

cat >sound_tone.c <<'EOF'
#include "coleco.h"
int main() {
    coleco_sound_tone(1, 427);
    coleco_sound_tone(2, 1023 + 1024);
    coleco_sound_volume(1, 0);
    coleco_sound_volume(2, 7 + 16);
    return 1;
}
EOF
cat >sound_tone.py <<'EOF'
def check(s, ret):
    assert s.sound_log[:2] == [0xAB, 0x1A], s.sound_log
    assert s.tone == [0, 427, 1023], s.tone
    assert s.attenuation == [15, 0, 7, 15], s.attenuation
EOF
t sound_tone

cat >sound_period.c <<'EOF'
#include "coleco.h"
int main() {
    return coleco_sound_period(440) == 254 && coleco_sound_period(110) == 1017 &&
           coleco_sound_period(50) == 1023 && coleco_sound_period(0) == 1023 &&
           coleco_sound_period(65535) == 2 && coleco_sound_period(3500) == 32;
}
EOF
t sound_period

cat >sound_noise.c <<'EOF'
#include "coleco.h"
int main() {
    coleco_sound_noise(1, COLECO_NOISE_MEDIUM);
    coleco_sound_volume(COLECO_NOISE_CHANNEL, 3);
    coleco_sound_noise(0, COLECO_NOISE_TONE2);
    return 1;
}
EOF
cat >sound_noise.py <<'EOF'
def check(s, ret):
    assert s.sound_log == [0xE5, 0xF3, 0xE3], [hex(b) for b in s.sound_log]
    assert s.noise == 3 and s.attenuation[3] == 3
EOF
t sound_noise

cat >sound_off.c <<'EOF'
#include "coleco.h"
int main() {
    coleco_sound_volume(0, 0);
    coleco_sound_volume(3, 0);
    coleco_sound_off();
    coleco_out_sound(158);
    return 1;
}
EOF
cat >sound_off.py <<'EOF'
def check(s, ret):
    assert s.sound_log[2:] == [0x9F, 0xBF, 0xDF, 0xFF, 158], [hex(b) for b in s.sound_log]
    assert s.attenuation == [14, 15, 15, 15], s.attenuation
EOF
t sound_off

# --- colecorom -----------------------------------------------------------------------

# --format=colecorom is the same linked program as --format=raw, padded with $FF to a standard
# cartridge size (see colecorom_format_test.cpp for the format's own unit tests).
if "$RCC" --link --target=z80-coleco --format=colecorom --out=puts.col puts.o coleco.o >colecorom.log 2>&1 \
    && "$RCC" --link --target=z80-coleco --format=raw --out=puts_only.flat puts.o coleco.o >>colecorom.log 2>&1 \
    && python3 - "$PWD" >>colecorom.log 2>&1 <<'PY'
import sys
d = sys.argv[1] + "/"
flat = open(d + "puts_only.flat", "rb").read()
col = open(d + "puts.col", "rb").read()
assert len(col) in (8192, 16384, 24576, 32768), len(col)
assert col[:len(flat)] == flat
assert col[len(flat):] == b"\xff" * (len(col) - len(flat))
PY
then
    echo "PASS coleco_colecorom_format_matches_raw_link"
    pass=$((pass + 1))
else
    echo "FAIL coleco_colecorom_format_matches_raw_link"
    sed 's/^/    /' colecorom.log
    fail=1
fi

echo "$pass passed"
exit $fail
