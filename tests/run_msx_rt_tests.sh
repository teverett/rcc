#!/usr/bin/env bash
# Tests src/rt/msx/msx.c and the z80-msx cartridge entry sequence on z80-python through
# tests/msx_sim.py, which starts a cartridge from its header's INIT vector, models the MSX memory
# map (writes below $C000 are ignored and counted) and stands in for each BIOS routine msx.c calls
# with that routine's documented register interface and effect.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the MsxSim before
# the program starts, and an optional check(s, ret) run after it halts (by default ret must be 1).
# Every test also fails if the program wrote to ROM.
#
# Usage: tests/run_msx_rt_tests.sh [path/to/rcc]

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
cp "$ROOT_DIR/src/rt/msx/msx.h" "$ROOT_DIR/src/rt/msx/msx.c" .

fail=0
pass=0

if "$RCC" --target=z80-msx --format=coff --out=msx.o msx.c >msx.log 2>&1 && [ ! -s msx.log ]; then
    echo "PASS msx_builds_without_warnings"
    pass=$((pass + 1))
else
    echo "FAIL msx_builds_without_warnings"
    sed 's/^/    /' msx.log
    fail=1
fi

cat >drive.py <<'PY'
import sys
sys.dont_write_bytecode = True
sys.path.insert(0, sys.argv[3])
from msx_sim import MsxSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = MsxSim(sys.argv[1])
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
assert s.rom_writes == 0, "wrote to ROM %d times" % s.rom_writes
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME [EXTRA.o ...]: builds NAME.c, links it with msx.o (and any extra objects), and runs
# NAME.py's snippet on the result.
t() {
    local name="$1"
    shift
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=z80-msx --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=z80-msx --format=raw --out="$name.flat" "$name.o" "$@" msx.o >>"$name.log" 2>&1 \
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
    assert ret == 1, ret
    rom = s.mem
    assert rom[0x4000:0x4002] == b"AB", rom[0x4000:0x4002]
    assert rom[0x4002] | rom[0x4003] << 8 == 0x400A, "INIT doesn't point just past the header"
    assert rom[0x4004:0x400A] == bytes(6), "STATEMENT/DEVICE/TEXT aren't 0"
    assert rom[0x400A:0x400D] == b"\x31\x80\xf3", "_start doesn't begin with ld sp, $F380"
    assert s.cpu.sp == 0xF380, hex(s.cpu.sp)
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
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0xE000] == 0 and s.mem[0xF100] == 0, "RAM below the stack wasn't cleared"
EOF
t ram_globals

cat >ram_addresses.c <<'EOF'
int first;
int *where() { return &first; }
int main() { first = 4660; return where(); }
EOF
cat >ram_addresses.py <<'EOF'
def check(s, ret):
    assert 0xC000 <= ret < 0xF000, hex(ret)
    assert s.word(ret) == 4660
EOF
t ram_addresses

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
"$RCC" --target=z80-msx --format=coff --out=ram_other.o ram_other.c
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
char big[12400];
int main() { big[0] = 1; return big[0]; }
EOF
if "$RCC" --target=z80-msx --format=coff --out=ram_too_big.o ram_too_big.c >ram_too_big.log 2>&1 \
    && ! "$RCC" --link --target=z80-msx --format=raw --out=ram_too_big.flat ram_too_big.o >>ram_too_big.log 2>&1 \
    && grep -q "MSX linker: .* bytes of RAM" ram_too_big.log && [ ! -e ram_too_big.flat ]; then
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
if "$RCC" --target=z80-msx --format=raw --out=ram_whole_program.flat ram_whole_program.c >ram_whole_program.log 2>&1 \
    && printf 'def check(s, ret):\n    assert ret == 27, ret\n' >ram_whole_program.py \
    && python3 drive.py ram_whole_program.flat ram_whole_program.py "$SCRIPT_DIR" >>ram_whole_program.log 2>&1; then
    echo "PASS ram_whole_program_compile"
    pass=$((pass + 1))
else
    echo "FAIL ram_whole_program_compile"
    sed 's/^/    /' ram_whole_program.log
    fail=1
fi

# The .rom image is the raw image padded with $FF to a standard cartridge size.
"$RCC" --target=z80-msx --format=coff --out=rom_image.o ram_whole_program.c
if "$RCC" --link --target=z80-msx --format=msxrom --out=rom_image.rom rom_image.o >rom_image.log 2>&1 \
    && "$RCC" --link --target=z80-msx --format=raw --out=rom_image.flat rom_image.o >>rom_image.log 2>&1 \
    && printf 'def check(s, ret):\n    assert ret == 27, ret\n' >rom_image.py \
    && python3 drive.py rom_image.rom rom_image.py "$SCRIPT_DIR" >>rom_image.log 2>&1 \
    && python3 - rom_image.rom rom_image.flat >>rom_image.log 2>&1 <<'PY'
import sys
rom = open(sys.argv[1], "rb").read()
raw = open(sys.argv[2], "rb").read()
assert len(rom) == 8192, len(rom)
assert rom[:len(raw)] == raw
assert set(rom[len(raw):]) == {0xFF}
PY
then
    echo "PASS msxrom_format_image"
    pass=$((pass + 1))
else
    echo "FAIL msxrom_format_image"
    sed 's/^/    /' rom_image.log
    fail=1
fi

# --- Console and screen text ----------------------------------------------------------

cat >console_puts.c <<'EOF'
#include "msx.h"
int main() {
    msx_puts("HI!");
    msx_putc(13);
    return 1;
}
EOF
cat >console_puts.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.screen == [72, 73, 33, 13], s.screen
EOF
t console_puts

cat >console_getc.c <<'EOF'
#include "msx.h"
int main() {
    char a;
    char b;
    a = msx_getc();
    b = msx_getc();
    return a == 81 && b == 122;
}
EOF
cat >console_getc.py <<'EOF'
def setup(s):
    s.keys = [81, 122]
EOF
t console_getc

cat >console_kbhit.c <<'EOF'
#include "msx.h"
int main() {
    unsigned char before;
    unsigned char after;
    before = msx_kbhit();
    msx_kill_buffer();
    after = msx_kbhit();
    return before == 1 && after == 0;
}
EOF
cat >console_kbhit.py <<'EOF'
def setup(s):
    s.keys = [65]
def check(s, ret):
    assert ret == 1, ret
    assert s.names() == ["CHSNS", "KILBUF", "CHSNS"], s.names()
EOF
t console_kbhit

cat >console_screen.c <<'EOF'
#include "msx.h"
int main() {
    msx_cls();
    msx_locate(12, 7);
    msx_beep();
    return 1;
}
EOF
cat >console_screen.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cls_count == 1, "CLS wasn't entered with Z set"
    assert s.cursor == (12, 7), s.cursor
    assert s.beeps == 1
EOF
t console_screen

cat >console_break.c <<'EOF'
#include "msx.h"
int main() { return msx_break_pressed(); }
EOF
cat >console_break.py <<'EOF'
def setup(s):
    s.ctrl_stop = True
EOF
t console_break
cat >console_nobreak.c <<'EOF'
#include "msx.h"
int main() { return msx_break_pressed() == 0; }
EOF
t console_nobreak

cat >console_fnkeys.c <<'EOF'
#include "msx.h"
int main() {
    msx_hide_fnkeys();
    msx_show_fnkeys();
    msx_init_fnkeys();
    return 1;
}
EOF
cat >console_fnkeys.py <<'EOF'
def check(s, ret):
    assert s.names() == ["ERAFNK", "DSPFNK", "INIFNK"], s.names()
EOF
t console_fnkeys

# --- Keyboard and joystick -------------------------------------------------------------

cat >keyboard_row.c <<'EOF'
#include "msx.h"
int main() { return msx_keyboard_row(8) == 254 && msx_keyboard_row(0) == 255; }
EOF
cat >keyboard_row.py <<'EOF'
def setup(s):
    s.matrix[8] = 0xFE
EOF
t keyboard_row

cat >joystick.c <<'EOF'
#include "msx.h"
int main() {
    return msx_joystick(0) == MSX_STICK_UP_LEFT && msx_joystick(1) == MSX_STICK_DOWN
        && msx_joystick(2) == MSX_STICK_CENTER;
}
EOF
cat >joystick.py <<'EOF'
def setup(s):
    s.stick = [8, 5, 0]
def check(s, ret):
    assert ret == 1, ret
    assert [c[1] for c in s.calls] == [0, 1, 2], s.calls
EOF
t joystick

cat >joystick_codes.c <<'EOF'
#include "msx.h"
int main() {
    return MSX_STICK_UP == 1 && MSX_STICK_UP_RIGHT == 2 && MSX_STICK_RIGHT == 3
        && MSX_STICK_DOWN_RIGHT == 4 && MSX_STICK_DOWN == 5 && MSX_STICK_DOWN_LEFT == 6
        && MSX_STICK_LEFT == 7 && MSX_STICK_UP_LEFT == 8 && MSX_STICK_CENTER == 0;
}
EOF
t joystick_codes

cat >trigger.c <<'EOF'
#include "msx.h"
int main() { return msx_trigger(0) == 0 && msx_trigger(3) == 1; }
EOF
cat >trigger.py <<'EOF'
def setup(s):
    s.trig[3] = 1
EOF
t trigger

cat >paddle_pad.c <<'EOF'
#include "msx.h"
int main() { return msx_paddle(4) == 123 && msx_touchpad(5) == 77; }
EOF
cat >paddle_pad.py <<'EOF'
def setup(s):
    s.paddle[4] = 123
    s.pad[5] = 77
EOF
t paddle_pad

# --- VDP -------------------------------------------------------------------------------

cat >vdp_regs.c <<'EOF'
#include "msx.h"
int main() {
    msx_vdp_write_reg(7, 241);
    msx_vdp_write_reg(1, 226);
    return msx_vdp_status() == 159;
}
EOF
cat >vdp_regs.py <<'EOF'
def setup(s):
    s.vdp_status = 159
def check(s, ret):
    assert ret == 1, ret
    assert s.vdp_regs[7] == 241 and s.vdp_regs[1] == 226, s.vdp_regs
EOF
t vdp_regs

cat >vram_byte.c <<'EOF'
#include "msx.h"
int main() {
    msx_vram_write(8192, 42);
    msx_vram_write(16383, 7);
    return msx_vram_read(8192) == 42 && msx_vram_read(16383) == 7;
}
EOF
cat >vram_byte.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vram[8192] == 42 and s.vram[16383] == 7
EOF
t vram_byte

cat >vram_block.c <<'EOF'
#include "msx.h"
unsigned char src[4] = {1, 2, 3, 4};
unsigned char back[6];
int main() {
    msx_vram_fill(256, 170, 6);
    msx_ram_to_vram(&src, 257, 4);
    msx_vram_to_ram(256, &back, 6);
    return back[0] == 170 && back[1] == 1 && back[4] == 4 && back[5] == 170;
}
EOF
cat >vram_block.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.vram[255:263]) == bytes([0, 170, 1, 2, 3, 4, 170, 0]), s.vram[255:263]
EOF
t vram_block

cat >vdp_modes.c <<'EOF'
#include "msx.h"
int main() {
    msx_screen_off();
    msx_init_graphics_mode();
    msx_init_multicolor_mode();
    msx_init_text32_mode();
    msx_init_text_mode();
    msx_screen_mode(2);
    msx_screen_on();
    return 1;
}
EOF
cat >vdp_modes.py <<'EOF'
def check(s, ret):
    assert s.names() == ["DISSCR", "INIGRP", "INIMLT", "INIT32", "INITXT", "CHGMOD", "ENASCR"], s.names()
    assert s.calls[5][1] == 2, s.calls[5]
    assert s.screen_mode == 2 and s.display
EOF
t vdp_modes

cat >vdp_colors.c <<'EOF'
#include "msx.h"
int main() {
    msx_screen_mode(1);
    msx_set_colors(11, 1, 6);
    return 1;
}
EOF
cat >vdp_colors.py <<'EOF'
def check(s, ret):
    assert s.colors_applied == (1, 11, 1, 6), s.colors_applied
EOF
t vdp_colors

cat >vdp_grpprt.c <<'EOF'
#include "msx.h"
int main() {
    msx_init_graphics_mode();
    msx_graphics_putc(65);
    msx_graphics_putc(66);
    return 1;
}
EOF
cat >vdp_grpprt.py <<'EOF'
def check(s, ret):
    assert s.graphics_text == [65, 66], s.graphics_text
EOF
t vdp_grpprt

# --- Sprites -----------------------------------------------------------------------------

cat >sprites_small.c <<'EOF'
#include "msx.h"
int main() {
    msx_clear_sprites();
    return msx_sprite_size() == 8 && msx_sprite_pattern_addr(3) == 14360
        && msx_sprite_attr_addr(5) == 6932;
}
EOF
cat >sprites_small.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.sprites_cleared
EOF
t sprites_small

cat >sprites_big.c <<'EOF'
#include "msx.h"
int main() {
    msx_vdp_write_reg(1, 226);
    return msx_sprite_size() == 32 && msx_sprite_pattern_addr(3) == 14432;
}
EOF
t sprites_big

# --- PSG ---------------------------------------------------------------------------------

cat >psg_rw.c <<'EOF'
#include "msx.h"
int main() {
    msx_psg_write(0, 254);
    msx_psg_write(8, 15);
    return msx_psg_read(0) == 254 && msx_psg_read(8) == 15;
}
EOF
cat >psg_rw.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.psg[0] == 254 and s.psg[8] == 15
EOF
t psg_rw

cat >psg_init.c <<'EOF'
#include "msx.h"
int main() {
    msx_psg_write(8, 15);
    msx_psg_init();
    msx_sound_bit(1);
    return msx_psg_read(8) == 0 && msx_psg_read(7) == 184;
}
EOF
cat >psg_init.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.sound_bit == 1
EOF
t psg_init

# --- Printer -----------------------------------------------------------------------------

cat >printer_ok.c <<'EOF'
#include "msx.h"
int main() { return msx_lpt_ready() && msx_lpt_putc(80) && msx_lpt_putc(10); }
EOF
cat >printer_ok.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.printer == [80, 10], s.printer
EOF
t printer_ok

cat >printer_busy.c <<'EOF'
#include "msx.h"
int main() { return msx_lpt_ready() == 0 && msx_lpt_putc(80) == 0; }
EOF
cat >printer_busy.py <<'EOF'
def setup(s):
    s.printer_ready = False
def check(s, ret):
    assert ret == 1, ret
    assert s.printer == []
EOF
t printer_busy

# --- Cassette ----------------------------------------------------------------------------

cat >tape_read.c <<'EOF'
#include "msx.h"
int main() {
    int a;
    int b;
    int c;
    if (!msx_tape_read_header()) return 0;
    a = msx_tape_read();
    b = msx_tape_read();
    c = msx_tape_read();
    msx_tape_read_end();
    return a == 0 && b == 200 && c == -1;
}
EOF
cat >tape_read.py <<'EOF'
def setup(s):
    s.tape_in = [0, 200]
def check(s, ret):
    assert ret == 1, ret
    assert s.tape_out == ["read-end"], s.tape_out
EOF
t tape_read

cat >tape_noheader.c <<'EOF'
#include "msx.h"
int main() { return msx_tape_read_header() == 0; }
EOF
cat >tape_noheader.py <<'EOF'
def setup(s):
    s.tape_header_ok = False
EOF
t tape_noheader

cat >tape_write.c <<'EOF'
#include "msx.h"
int main() {
    int ok;
    ok = msx_tape_write_header(1) && msx_tape_write(31) && msx_tape_write(0);
    msx_tape_write_end();
    msx_tape_motor(0);
    return ok;
}
EOF
cat >tape_write.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.tape_out == ["long-header", 31, 0, "write-end"], s.tape_out
    assert s.motor == 0
EOF
t tape_write

cat >tape_motor.c <<'EOF'
#include "msx.h"
int main() {
    msx_tape_motor(1);
    msx_tape_motor(255);
    msx_tape_motor(255);
    return 1;
}
EOF
cat >tape_motor.py <<'EOF'
def check(s, ret):
    assert [c[1] for c in s.calls] == [1, 255, 255], s.calls
    assert s.motor == 1
EOF
t tape_motor

# --- System ------------------------------------------------------------------------------

cat >system_lamps.c <<'EOF'
#include "msx.h"
int main() {
    msx_caps_lamp(1);
    return msx_primary_slots() == 240;
}
EOF
cat >system_lamps.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.caps == 1
EOF
t system_lamps

cat >system_slots.c <<'EOF'
#include "msx.h"
int main() {
    msx_slot_write(131, 32768, 77);
    return msx_slot_read(131, 32768) == 77 && msx_slot_read(1, 16384) == 65;
}
EOF
cat >system_slots.py <<'EOF'
def setup(s):
    s.slots[(1, 0x4000)] = 65
def check(s, ret):
    assert ret == 1, ret
    assert s.slots[(131, 0x8000)] == 77
EOF
t system_slots

cat >system_jiffy.c <<'EOF'
#include "msx.h"
int main() { return msx_jiffy() == 4660; }
EOF
cat >system_jiffy.py <<'EOF'
def setup(s):
    s.mem[0xFC9E] = 0x34
    s.mem[0xFC9F] = 0x12
EOF
t system_jiffy

echo "$pass passed"
if [ "$fail" -ne 0 ]; then
    echo "msx rt tests FAILED" >&2
    exit 1
fi
echo "all msx rt tests passed"
