#!/usr/bin/env bash
# Tests src/rt/gameboy/ (gameboy.c, gameboy_lcd.c, gameboy_timer.c, gameboy_sound.c) and the
# sm83-gameboy cartridge header/entry sequence on PyBoy, a real Game Boy emulator
# (`pip install pyboy`), by linking each program with --format=gbrom and running the real
# cartridge image.
#
# Each test is a C program plus a Python snippet: an optional setup(pb) run before ticking, and
# a check(pb, ret) run after a fixed number of frames (ret is the program's own result, read
# back from HL - see src/codegen/sm83/SM83GameboyEntry.h).
#
# Usage: tests/run_gameboy_rt_tests.sh [path/to/rcc]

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
if ! python3 -c "import pyboy" >/dev/null 2>&1; then
    echo "pyboy not found - install it (e.g. 'pip install pyboy') to run this test" >&2
    exit 1
fi

LIB_DIR="$ROOT_DIR/src/rt/gameboy"
LIBS="gameboy gameboy_lcd gameboy_timer gameboy_sound"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$LIB_DIR"/*.h "$LIB_DIR"/*.c .

fail=0
pass=0

for lib in $LIBS; do
    if "$RCC" --target=sm83-gameboy --format=coff --out="$lib.o" "$lib.c" >"$lib.log" 2>&1 \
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
from pyboy import PyBoy

ns = {}
exec(open(sys.argv[2]).read(), ns)
pb = PyBoy(sys.argv[1], window="null")
# The console's own boot ROM (logo scroll + checksum check) runs first and takes a little under
# 80 frames before the cartridge's own code ever starts, so the default leaves generous room
# above that before the program itself even begins.
frames = ns.get("FRAMES", 150)
if "setup" in ns:
    ns["setup"](pb)
for _ in range(frames):
    pb.tick()
ret = pb.register_file.HL
if "check" in ns:
    ns["check"](pb, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
pb.stop()
PY

# t NAME [EXTRA.o ...]: builds NAME.c, links it (with every library object and any extra
# objects) as a real cartridge image, and runs NAME.py's snippet on the result.
t() {
    local name="$1"
    shift
    [ -f "$name.py" ] || : >"$name.py"
    local objs=""
    for lib in $LIBS; do objs="$objs $lib.o"; done
    # shellcheck disable=SC2086
    if "$RCC" --target=sm83-gameboy --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=sm83-gameboy --format=gbrom --out="$name.gb" "$name.o" "$@" $objs >>"$name.log" 2>&1 \
        && python3 drive.py "$name.gb" "$name.py" >>"$name.log" 2>&1; then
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
# The header itself is already exercised byte-for-byte by tests/gameboyrom_format_test.cpp; this
# test only confirms a program built this way actually boots and runs on a real emulator.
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
"$RCC" --target=sm83-gameboy --format=coff --out=ram_other.o ram_other.c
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
char big[8000];
int main() { big[0] = 1; return big[0]; }
EOF
if "$RCC" --target=sm83-gameboy --format=coff --out=ram_too_big.o ram_too_big.c >ram_too_big.log 2>&1 \
    && ! "$RCC" --link --target=sm83-gameboy --format=raw --out=ram_too_big.flat ram_too_big.o >>ram_too_big.log 2>&1 \
    && grep -q "bytes of Work RAM" ram_too_big.log; then
    echo "PASS ram_overflow_is_a_link_error"
    pass=$((pass + 1))
else
    echo "FAIL ram_overflow_is_a_link_error"
    sed 's/^/    /' ram_too_big.log
    fail=1
fi

cat >recursion.c <<'EOF'
int fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}
int main() { return fact(6) == 720; }
EOF
t recursion

# --- LCD / display control --------------------------------------------------------------

cat >lcd_on_off.c <<'EOF'
#include "gameboy.h"
int main() {
    unsigned char offStillHasOnBitClear;
    gameboy_lcd_off();
    offStillHasOnBitClear = (gameboy_lcdc() & GAMEBOY_LCDC_ON) == 0;
    gameboy_lcd_on(GAMEBOY_LCDC_BG_ENABLE | GAMEBOY_LCDC_OBJ_ENABLE);
    return offStillHasOnBitClear && gameboy_lcdc() == 0x83;
}
EOF
t lcd_on_off

cat >lcd_palette_scroll.c <<'EOF'
#include "gameboy.h"
int main() {
    gameboy_set_bg_palette(0xE4);
    gameboy_set_obj_palette(0, 0xD0);
    gameboy_set_obj_palette(1, 0x93);
    gameboy_set_scroll(12, 34);
    return 1;
}
EOF
cat >lcd_palette_scroll.py <<'EOF'
def check(pb, ret):
    assert ret == 1, ret
    assert pb.memory[0xFF47] == 0xE4
    assert pb.memory[0xFF48] == 0xD0
    assert pb.memory[0xFF49] == 0x93
    assert pb.memory[0xFF43] == 12 and pb.memory[0xFF42] == 34
EOF
t lcd_palette_scroll

cat >lcd_tiles.c <<'EOF'
#include "gameboy.h"
unsigned char pat[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
int main() {
    gameboy_lcd_off();
    gameboy_load_tile_pattern(5, &pat);
    gameboy_set_tile(3, 7, 5);
    return gameboy_get_tile(3, 7) == 5;
}
EOF
cat >lcd_tiles.py <<'EOF'
def check(pb, ret):
    assert ret == 1, ret
    assert pb.memory[0x9800 + 7 * 32 + 3] == 5
    assert bytes(pb.memory[0x8000 + 5 * 16 + i] for i in range(16)) == bytes(range(1, 17))
EOF
t lcd_tiles

cat >lcd_vblank.c <<'EOF'
#include "gameboy.h"
int main() {
    int i;
    for (i = 0; i < 3; i++) gameboy_wait_vblank();
    return gameboy_ly() >= 144;
}
EOF
t lcd_vblank

# --- Joypad ------------------------------------------------------------------------------

cat >joypad_idle.c <<'EOF'
#include "gameboy.h"
int main() { return gameboy_joypad() == 0; }
EOF
t joypad_idle

cat >joypad_pressed.c <<'EOF'
#include "gameboy.h"
int main() { return gameboy_joypad(); }
EOF
cat >joypad_pressed.py <<'EOF'
def setup(pb):
    pb.button_press("a")
    pb.button_press("right")
def check(pb, ret):
    assert ret & 0x11 == 0x11, hex(ret)
EOF
t joypad_pressed

# --- Timer -------------------------------------------------------------------------------

cat >timer_start_stop.c <<'EOF'
#include "gameboy.h"
int main() {
    unsigned char before;
    gameboy_timer_start(GAMEBOY_TAC_CLOCK_1024, 10);
    before = gameboy_timer_value();
    gameboy_timer_stop();
    /* TIMA only ever counts up from the reload value once started - how far depends on exactly
       how many cycles the two calls above took, not on anything this test controls. */
    return before >= 10;
}
EOF
cat >timer_start_stop.py <<'EOF'
def check(pb, ret):
    assert ret == 1, ret
    assert pb.memory[0xFF07] & 0x04 == 0, "timer should be stopped (TAC enable bit clear)"
EOF
t timer_start_stop

cat >timer_div.c <<'EOF'
#include "gameboy.h"
int main() { return gameboy_div() >= 0; }
EOF
t timer_div

# --- Sound -------------------------------------------------------------------------------

cat >sound_poke.c <<'EOF'
#include "gameboy.h"
int main() {
    gameboy_sound_poke(GAMEBOY_NR52, 0x80);
    gameboy_sound_poke(GAMEBOY_NR10, 0x7F);
    gameboy_sound_poke(GAMEBOY_NR12, 0xF0);
    gameboy_sound_poke(GAMEBOY_NR14, 0x87);
    return (gameboy_sound_peek(GAMEBOY_NR52) & 0x80) && gameboy_sound_peek(GAMEBOY_NR12) == 0xF0;
}
EOF
t sound_poke

cat >sound_wave_ram.c <<'EOF'
#include "gameboy.h"
int main() {
    gameboy_sound_poke(GAMEBOY_WAVE_RAM, 0xAB);
    gameboy_sound_poke(GAMEBOY_WAVE_RAM + 15, 0xCD);
    return gameboy_sound_peek(GAMEBOY_WAVE_RAM) == 0xAB && gameboy_sound_peek(GAMEBOY_WAVE_RAM + 15) == 0xCD;
}
EOF
t sound_wave_ram

# --- Serial ------------------------------------------------------------------------------

cat >serial_putc.c <<'EOF'
#include "gameboy.h"
int main() {
    gameboy_putc('X');
    return (gameboy_peek(0xFF02) & 0x80) == 0;
}
EOF
t serial_putc

cat >serial_puts.c <<'EOF'
#include "gameboy.h"
int main() {
    gameboy_puts("HELLO");
    return 1;
}
EOF
t serial_puts

# --- Interrupts --------------------------------------------------------------------------

cat >interrupts.c <<'EOF'
#include "gameboy.h"
int main() {
    gameboy_set_interrupts_enabled(GAMEBOY_INT_VBLANK | GAMEBOY_INT_TIMER);
    gameboy_clear_interrupt_flags(0xFF);
    return 1;
}
EOF
cat >interrupts.py <<'EOF'
def check(pb, ret):
    assert ret == 1, ret
    assert pb.memory[0xFFFF] == 0x05, hex(pb.memory[0xFFFF])
EOF
t interrupts

echo "$pass passed"
exit $fail
