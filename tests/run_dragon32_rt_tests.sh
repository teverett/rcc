#!/usr/bin/env bash
# Tests src/rt/dragon32/ (dragon32.c, dragon32_input.c, dragon32_sound.c, dragon32_video.c,
# dragon32_io.c) on tests/m6809_cpu.py through tests/dragon32_sim.py, which models the PIAs, SAM,
# printer port, BASIC ROM cassette vectors and memory map a program sees after BASIC's
# CLOADM/LOADM and EXEC, including a periodic IRQ.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the DragonSim
# before the program starts, and an optional check(s, ret) run after it halts (by default ret
# must be 1). A snippet may set IRQ_EVERY to raise an IRQ every that many instructions.
#
# Usage: tests/run_dragon32_rt_tests.sh [path/to/rcc]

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

LIB_DIR="$ROOT_DIR/src/rt/dragon32"
LIBS="dragon32 dragon32_input dragon32_sound dragon32_video dragon32_io"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$LIB_DIR"/*.h "$LIB_DIR"/*.c .

fail=0
pass=0

for lib in $LIBS; do
    if "$RCC" --target=6809 --format=coff --out="$lib.o" "$lib.c" >"$lib.log" 2>&1 \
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
from dragon32_sim import DragonSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = DragonSim(sys.argv[1], irq_every=ns.get("IRQ_EVERY", 0))
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
assert s.rom_writes == 0, "wrote to the ROM area %d times" % s.rom_writes
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME: builds NAME.c, links it at $3000 with every library object, and runs NAME.py's
# snippet.
t() {
    local name="$1"
    [ -f "$name.py" ] || : >"$name.py"
    local objs=""
    for lib in $LIBS; do objs="$objs $lib.o"; done
    # shellcheck disable=SC2086
    if "$RCC" --target=6809 --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=6809 --format=raw --out="$name.flat" "$name.o" $objs >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        sed 's/^/    /' "$name.log"
        fail=1
    fi
}

# --- Text screen: normal-video codes, cursor, scrolling ---

cat >cls_fills_normal_spaces.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_cls();
    return 1;
}
EOF
cat >cls_fills_normal_spaces.py <<'EOF'
def setup(s):
    for a in range(0x0400, 0x0600):
        s.mem[a] = 0x01
def check(s, ret):
    assert ret == 1, ret
    assert all(s.mem[a] == 0x60 for a in range(0x0400, 0x0600))
    assert s.mem[0x0600] == 0
EOF
t cls_fills_normal_spaces

cat >putc_normal_video_codes.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_putc(0, 0, 'A');
    dragon32_putc(0, 1, '0');
    dragon32_putc(0, 2, ' ');
    dragon32_putc(0, 3, '@');
    dragon32_putc(15, 31, '?');
    dragon32_putc(1, 0, 'a');
    dragon32_putc(1, 1, 'z');
    dragon32_putc(1, 2, 128 + 'B');
    return 1;
}
EOF
cat >putc_normal_video_codes.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [s.screen_byte(0, c) for c in range(4)] == [0x41, 0x70, 0x60, 0x40]
    assert s.screen_byte(15, 31) == 0x7F
    assert [s.screen_byte(1, c) for c in range(3)] == [0x01, 0x1A, 0x42]
EOF
t putc_normal_video_codes

cat >putraw_and_getraw.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_putraw(3, 4, 0x01);
    dragon32_putraw(3, 5, 0xFF);
    if (dragon32_getraw(3, 4) != 0x01) return 2;
    if (dragon32_getraw(3, 5) != 0xFF) return 3;
    if (dragon32_getraw(3, 6) != 0x60) return 4;
    return 1;
}
EOF
t putraw_and_getraw

cat >puts_writes_string.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_cls();
    dragon32_puts(7, 9, "HELLO, WORLD!");
    return 1;
}
EOF
cat >puts_writes_string.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    text = "HELLO, WORLD!"
    for i, ch in enumerate(text):
        assert s.screen_byte(7, 9 + i) == (ord(ch) & 63) | 64, (i, s.screen_byte(7, 9 + i))
    assert s.screen_byte(7, 8) == 0x60 and s.screen_byte(7, 9 + len(text)) == 0x60
EOF
t puts_writes_string

cat >puts_lowercase_inverse.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_puts(4, 0, "Hi{");
    return 1;
}
EOF
cat >puts_lowercase_inverse.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [s.screen_byte(4, c) for c in range(3)] == [0x48, 0x09, 0x1B]
EOF
t puts_lowercase_inverse

cat >print_wraps_and_newlines.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_cls();
    dragon32_gotoxy(2, 30);
    dragon32_print("ABC\nD");
    return 1;
}
EOF
cat >print_wraps_and_newlines.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.screen_byte(2, 30) == 0x41 and s.screen_byte(2, 31) == 0x42
    assert s.screen_byte(3, 0) == 0x43
    assert s.screen_byte(4, 0) == 0x44
    assert s.screen_byte(3, 1) == 0x60
EOF
t print_wraps_and_newlines

cat >print_scrolls_at_bottom.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_cls();
    dragon32_puts(1, 0, "KEEP");
    dragon32_puts(0, 0, "GONE");
    dragon32_gotoxy(15, 0);
    dragon32_print("X\nY");
    return 1;
}
EOF
cat >print_scrolls_at_bottom.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [s.screen_byte(0, c) for c in range(4)] == [0x4B, 0x45, 0x45, 0x50]
    assert s.screen_byte(14, 0) == 0x58
    assert s.screen_byte(15, 0) == 0x59
    assert s.screen_byte(15, 1) == 0x60
EOF
t print_scrolls_at_bottom

# --- Semigraphics-4 SET/RESET/POINT ---

cat >set_quadrants_and_color.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_cls();
    dragon32_set(0, 0, 4);
    dragon32_set(3, 1, 2);
    dragon32_set(63, 31, 8);
    return 1;
}
EOF
cat >set_quadrants_and_color.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.screen_byte(0, 0) == 0x80 | (3 << 4) | 8, hex(s.screen_byte(0, 0))
    assert s.screen_byte(0, 1) == 0x80 | (1 << 4) | 1, hex(s.screen_byte(0, 1))
    assert s.screen_byte(15, 31) == 0x80 | (7 << 4) | 1, hex(s.screen_byte(15, 31))
EOF
t set_quadrants_and_color

cat >set_reset_point.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_cls();
    if (dragon32_point(10, 10) != -1) return 2;
    dragon32_set(10, 10, 3);
    dragon32_set(11, 10, 3);
    if (dragon32_point(10, 10) != 3) return 3;
    if (dragon32_point(10, 11) != 0) return 4;
    dragon32_reset(10, 10);
    if (dragon32_point(10, 10) != 0) return 5;
    if (dragon32_point(11, 10) != 3) return 6;
    dragon32_puts(0, 0, "A");
    dragon32_reset(0, 0);
    if (dragon32_getraw(0, 0) != 0x80) return 7;
    return 1;
}
EOF
t set_reset_point

# --- Keyboard matrix ---

cat >kbd_column_reports_rows.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_kbd_column(1) != 5) return 2;
    if (dragon32_kbd_column(2) != 0) return 3;
    if (dragon32_kbd_column(7) != 64) return 4;
    if (!dragon32_key_down(0, 1)) return 5;
    if (dragon32_key_down(1, 1)) return 6;
    return 1;
}
EOF
cat >kbd_column_reports_rows.py <<'EOF'
def setup(s):
    s.keys = {(0, 1), (2, 1), (6, 7)}
def check(s, ret):
    assert ret == 1, ret
    assert s.pia0.out[1] == 0xFF
EOF
t kbd_column_reports_rows

cat >inkey_letter.c <<'EOF'
#include "dragon32.h"
int main() {
    return dragon32_inkey();
}
EOF
cat >inkey_letter.py <<'EOF'
def setup(s):
    s.keys = {(5, 2)}
def check(s, ret):
    assert ret == ord('Z'), ret
EOF
t inkey_letter

cat >inkey_special_keys.c <<'EOF'
#include "dragon32.h"
int main() {
    return dragon32_inkey();
}
EOF
cat >inkey_special_keys.py <<'EOF'
def setup(s):
    s.keys = {(6, 0)}
def check(s, ret):
    assert ret == 13, ret
EOF
t inkey_special_keys

cat >inkey_arrow_and_none.c <<'EOF'
#include "dragon32.h"
int main() {
    int k;
    k = dragon32_inkey();
    if (k != DRAGON32_KEY_UP) return 2;
    return 1;
}
EOF
cat >inkey_arrow_and_none.py <<'EOF'
def setup(s):
    s.keys = {(5, 3)}
EOF
t inkey_arrow_and_none

cat >inkey_none_held.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_inkey() != 0) return 2;
    if (dragon32_any_key()) return 3;
    return 1;
}
EOF
cat >inkey_none_held.py <<'EOF'
def setup(s):
    s.keys = {(6, 7)}
EOF
t inkey_none_held

cat >inkey_shifted_symbols.c <<'EOF'
#include "dragon32.h"
int main() {
    return dragon32_inkey();
}
EOF
cat >inkey_shifted_symbols.py <<'EOF'
def setup(s):
    s.keys = {(0, 1), (6, 7)}
def check(s, ret):
    assert ret == ord('!'), ret
EOF
t inkey_shifted_symbols

cat >inkey_shift_slash.c <<'EOF'
#include "dragon32.h"
int main() {
    return dragon32_inkey();
}
EOF
cat >inkey_shift_slash.py <<'EOF'
def setup(s):
    s.keys = {(1, 7), (6, 7)}
def check(s, ret):
    assert ret == ord('?'), ret
EOF
t inkey_shift_slash

cat >inkey_ignores_fire_button.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_inkey() != 'Q') return 2;
    if (!dragon32_button(0)) return 3;
    return 1;
}
EOF
cat >inkey_ignores_fire_button.py <<'EOF'
def setup(s):
    s.buttons = {0}
    s.keys = {(4, 1)}
EOF
t inkey_ignores_fire_button

cat >getkey_waits_for_press_and_release.c <<'EOF'
#include "dragon32.h"
int main() {
    return dragon32_getkey();
}
EOF
cat >getkey_waits_for_press_and_release.py <<'EOF'
def setup(s):
    s.keys = {(3, 0)}
    s.key_window = (20000, 40000)
def check(s, ret):
    assert ret == ord('H'), ret
    assert s.cpu.icount >= 40000, s.cpu.icount
EOF
t getkey_waits_for_press_and_release

cat >kbd_scan_survives_irq.c <<'EOF'
#include "dragon32.h"
int main() {
    int i;
    i = 0;
    while (i < 50) {
        if (dragon32_inkey() != 'M') return 2;
        i = i + 1;
    }
    return 1;
}
EOF
cat >kbd_scan_survives_irq.py <<'EOF'
IRQ_EVERY = 97
def setup(s):
    s.keys = {(3, 5)}
def check(s, ret):
    assert ret == 1, ret
    assert s.irqs > 50, s.irqs
EOF
t kbd_scan_survives_irq

# --- Joysticks and fire buttons ---

cat >joystick_reads_each_axis.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_joystick(0) != 0) return 2;
    if (dragon32_joystick(1) != 63) return 3;
    if (dragon32_joystick(2) != 17) return 4;
    if (dragon32_joystick(3) != 40) return 5;
    return 1;
}
EOF
cat >joystick_reads_each_axis.py <<'EOF'
def setup(s):
    s.joy = [0, 63, 17, 40]
EOF
t joystick_reads_each_axis

cat >joystick_restores_mux_and_sound.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_sound_on();
    dragon32_dac(21);
    if (dragon32_joystick(3) != 33) return 2;
    return 1;
}
EOF
cat >joystick_restores_mux_and_sound.py <<'EOF'
IRQ_EVERY = 53
def setup(s):
    s.joy = [5, 5, 5, 33]
def check(s, ret):
    assert ret == 1, ret
    assert s.mux() == 0, s.mux()
    assert s.sound_enabled()
    assert s.dac() == 21, s.dac()
    assert not any(snd for level, snd in s.dac_writes[1:-1]), "sound stayed on during the read"
EOF
t joystick_restores_mux_and_sound

cat >buttons_read_each_side.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_button(0)) return 2;
    if (!dragon32_button(1)) return 3;
    return 1;
}
EOF
cat >buttons_read_each_side.py <<'EOF'
def setup(s):
    s.buttons = {1}
EOF
t buttons_read_each_side

cat >buttons_none_held.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_button(0) || dragon32_button(1)) return 2;
    return 1;
}
EOF
cat >buttons_none_held.py <<'EOF'
def setup(s):
    s.keys = {(0, 0), (1, 3)}
EOF
t buttons_none_held

# --- Sound ---

cat >sound_on_selects_dac.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_sound_on();
    return 1;
}
EOF
cat >sound_on_selects_dac.py <<'EOF'
def setup(s):
    s.pia0.cr[0] |= 0x38
    s.pia0.cr[1] |= 0x38
def check(s, ret):
    assert ret == 1, ret
    assert s.mux() == 0, s.mux()
    assert s.sound_enabled()
    assert s.pia0.cr[1] & 1, "PIA0 CRB's IRQ enable was lost"
EOF
t sound_on_selects_dac

cat >sound_off_and_dac_levels.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_sound_on();
    dragon32_dac(63);
    dragon32_dac(64 + 5);
    dragon32_sound_off();
    return 1;
}
EOF
cat >sound_off_and_dac_levels.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert not s.sound_enabled()
    assert [lvl for lvl, snd in s.dac_writes] == [63, 5], s.dac_writes
    assert not s.pia1.out[0] & 2, "printer strobe left active"
    assert s.printed == [], s.printed
EOF
t sound_off_and_dac_levels

cat >tone_square_wave.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_tone(3, 4, 40);
    return 1;
}
EOF
cat >tone_square_wave.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.dac_writes == [(40, True), (0, True)] * 4, s.dac_writes
EOF
t tone_square_wave

cat >tone_zero_cycles_is_silent.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_tone(3, 0, 40);
    return 1;
}
EOF
cat >tone_zero_cycles_is_silent.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.dac_writes == []
    assert s.sound_enabled()
EOF
t tone_zero_cycles_is_silent

# --- Video modes and bitmap graphics ---

cat >video_mode_rg6_and_base.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_video_base(DRAGON32_GFX_PAGE);
    dragon32_video_mode(DRAGON32_MODE_RG6, 1);
    if (dragon32_get_mode() != DRAGON32_MODE_RG6) return 2;
    if (dragon32_gfx_width() != 256 || dragon32_gfx_height() != 192) return 3;
    return 1;
}
EOF
cat >video_mode_rg6_and_base.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vdg() == 0xF8, hex(s.vdg())
    assert s.sam_v == 6, s.sam_v
    assert s.sam_f == 6, s.sam_f
EOF
t video_mode_rg6_and_base

cat >video_mode_table.c <<'EOF'
#include "dragon32.h"
int main() {
    int m;
    m = 0;
    while (m < 9) {
        dragon32_video_mode(m, 0);
        m = m + 1;
    }
    dragon32_video_mode(9, 1);
    if (dragon32_get_mode() != 8) return 2;
    dragon32_video_mode(DRAGON32_MODE_TEXT, 1);
    dragon32_video_base(DRAGON32_VIDEO_BASE);
    return 1;
}
EOF
cat >video_mode_table.py <<'EOF'
seen = []
def setup(s):
    orig = s.write
    def write(addr, value):
        orig(addr, value)
        if 0xFFC0 <= addr <= 0xFFC5:
            seen.append(s.sam_v)
    s.cpu.write = write
def check(s, ret):
    assert ret == 1, ret
    v = [seen[i * 3 + 2] for i in range(9)]
    assert v == [0, 1, 1, 2, 3, 4, 5, 6, 6], v
    assert s.vdg() == 0x08, hex(s.vdg())
    assert s.sam_v == 0 and s.sam_f == 2
EOF
t video_mode_table

cat >video_mode_keeps_low_bits.c <<'EOF'
#include "dragon32.h"
int main() {
    unsigned char *pb;
    pb = (unsigned char *)DRAGON32_PIA1_DB;
    dragon32_video_mode(DRAGON32_MODE_CG3, 0);
    if ((*pb & 0xF8) != 0xC0) return 2;
    if ((*pb & 0x07) != 0x01) return 3;
    return 1;
}
EOF
cat >video_mode_keeps_low_bits.py <<'EOF'
def setup(s):
    s.busy_until = 10 ** 9
def check(s, ret):
    assert ret == 1, ret
    assert s.pia1.ddr[1] == 0xF8
    assert s.sam_v == 4
EOF
t video_mode_keeps_low_bits

cat >gfx_pset_two_color.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_video_base(DRAGON32_GFX_PAGE);
    dragon32_video_mode(DRAGON32_MODE_RG6, 0);
    dragon32_gfx_cls(0);
    dragon32_gfx_pset(0, 0, 1);
    dragon32_gfx_pset(9, 0, 1);
    dragon32_gfx_pset(255, 191, 1);
    dragon32_gfx_pset(256, 0, 1);
    dragon32_gfx_pset(-1, 0, 1);
    if (dragon32_gfx_point(9, 0) != 1) return 2;
    if (dragon32_gfx_point(10, 0) != 0) return 3;
    if (dragon32_gfx_point(0, 192) != -1) return 4;
    return 1;
}
EOF
cat >gfx_pset_two_color.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    page = 0x0C00
    assert s.mem[page] == 0x80 and s.mem[page + 1] == 0x40, (s.mem[page], s.mem[page + 1])
    assert s.mem[page + 6143] == 0x01
    assert sum(s.mem[page:page + 6144]) == 0x80 + 0x40 + 0x01
    assert s.mem[page + 6144] == 0
EOF
t gfx_pset_two_color

cat >gfx_pset_four_color.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_video_base(DRAGON32_GFX_PAGE);
    dragon32_video_mode(DRAGON32_MODE_CG6, 0);
    dragon32_gfx_cls(1);
    dragon32_gfx_pset(0, 0, 3);
    dragon32_gfx_pset(1, 0, 0);
    dragon32_gfx_pset(127, 191, 2);
    if (dragon32_gfx_point(0, 0) != 3) return 2;
    if (dragon32_gfx_point(2, 0) != 1) return 3;
    if (dragon32_gfx_point(127, 191) != 2) return 4;
    return 1;
}
EOF
cat >gfx_pset_four_color.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    page = 0x0C00
    assert s.mem[page] == 0b11000101, bin(s.mem[page])
    assert s.mem[page + 1] == 0x55
    assert s.mem[page + 6143] == 0b01010110, bin(s.mem[page + 6143])
    assert s.mem[page + 6144] == 0
EOF
t gfx_pset_four_color

cat >gfx_ignored_in_text_mode.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_cls();
    dragon32_gfx_cls(1);
    dragon32_gfx_pset(0, 0, 1);
    if (dragon32_gfx_point(0, 0) != -1) return 2;
    if (dragon32_gfx_width() != 32) return 3;
    return 1;
}
EOF
cat >gfx_ignored_in_text_mode.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert all(s.mem[a] == 0x60 for a in range(0x0400, 0x0600))
EOF
t gfx_ignored_in_text_mode

cat >gfx_cls_small_mode.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_video_base(DRAGON32_GFX_PAGE);
    dragon32_video_mode(DRAGON32_MODE_RG1, 0);
    dragon32_gfx_cls(1);
    dragon32_gfx_pset(127, 63, 0);
    return 1;
}
EOF
cat >gfx_cls_small_mode.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    page = 0x0C00
    assert all(s.mem[a] == 0xFF for a in range(page, page + 1023))
    assert s.mem[page + 1023] == 0xFE
    assert s.mem[page + 1024] == 0
    assert s.sam_v == 1 and s.vdg() == 0x90
EOF
t gfx_cls_small_mode

# --- Dragon keyboard layout ---

cat >inkey_digit_row_zero.c <<'EOF'
#include "dragon32.h"
int main() {
    return dragon32_inkey();
}
EOF
cat >inkey_digit_row_zero.py <<'EOF'
def setup(s):
    s.keys = {(0, 1)}
def check(s, ret):
    assert ret == ord('1'), ret
EOF
t inkey_digit_row_zero

cat >inkey_letter_rows_two_to_five.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_inkey() != 'P') return 2;
    if (!dragon32_key_down(4, 0)) return 3;
    return 1;
}
EOF
cat >inkey_letter_rows_two_to_five.py <<'EOF'
def setup(s):
    s.keys = {(4, 0)}
EOF
t inkey_letter_rows_two_to_five

cat >inkey_shift_leaves_letters.c <<'EOF'
#include "dragon32.h"
int main() {
    return dragon32_inkey();
}
EOF
cat >inkey_shift_leaves_letters.py <<'EOF'
def setup(s):
    s.keys = {(2, 1), (6, 7)}
def check(s, ret):
    assert ret == ord('A'), ret
EOF
t inkey_shift_leaves_letters

# --- DAC writes leave the printer strobe alone ---

cat >dac_keeps_strobe_bit.c <<'EOF'
#include "dragon32.h"
int main() {
    unsigned char *pa;
    pa = (unsigned char *)DRAGON32_PIA1_DA;
    dragon32_dac(5);
    if ((*pa & 2) == 0) return 2;
    *pa = *pa & 253;
    dragon32_dac(9);
    if (*pa & 2) return 3;
    return 1;
}
EOF
cat >dac_keeps_strobe_bit.py <<'EOF'
def setup(s):
    s.pia1.out[0] = 0x02
def check(s, ret):
    assert ret == 1, ret
    assert s.printed == [], s.printed
EOF
t dac_keeps_strobe_bit

cat >joystick_never_strobes_printer.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_joystick(0) != 45) return 2;
    if (dragon32_joystick(2) != 7) return 3;
    return 1;
}
EOF
cat >joystick_never_strobes_printer.py <<'EOF'
def setup(s):
    s.joy = [45, 0, 7, 0]
def check(s, ret):
    assert ret == 1, ret
    assert s.printed == [], s.printed
    assert not s.pia1.out[0] & 2
EOF
t joystick_never_strobes_printer

# --- Printer port ---

cat >printer_sends_bytes.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_printer_print("HI");
    dragon32_printer_putc(13);
    dragon32_printer_putc(200);
    return 1;
}
EOF
cat >printer_sends_bytes.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.printed == [0x48, 0x49, 0x0D, 0xC8], s.printed
    assert not s.pia1.out[0] & 2, "strobe left active"
    assert s.pia0.out[1] == 0xFF, "keyboard columns left selected"
EOF
t printer_sends_bytes

cat >printer_waits_while_busy.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_printer_print("ABC");
    return 1;
}
EOF
cat >printer_waits_while_busy.py <<'EOF'
def setup(s):
    s.printer_busy = 3000
def check(s, ret):
    assert ret == 1, ret
    assert s.printed == [0x41, 0x42, 0x43], s.printed
    assert s.cpu.icount >= 6000, s.cpu.icount
EOF
t printer_waits_while_busy

cat >printer_busy_line.c <<'EOF'
#include "dragon32.h"
int main() {
    return dragon32_printer_busy();
}
EOF
cat >printer_busy_line.py <<'EOF'
def setup(s):
    s.busy_until = 10 ** 9
def check(s, ret):
    assert ret == 1, ret
EOF
t printer_busy_line

cat >printer_idle_line.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_printer_busy()) return 2;
    return 1;
}
EOF
t printer_idle_line

# --- Cassette ---

cat >motor_on_and_off.c <<'EOF'
#include "dragon32.h"
int main() {
    unsigned char *cra;
    cra = (unsigned char *)DRAGON32_PIA1_CRA;
    dragon32_motor_on();
    if ((*cra & 56) != 56) return 2;
    dragon32_motor_off();
    if ((*cra & 56) != 48) return 3;
    dragon32_motor_on();
    return 1;
}
EOF
cat >motor_on_and_off.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.motor()
    assert s.pia1.cr[0] & 0x04, "PIA1 CRA lost its data-register select"
EOF
t motor_on_and_off

cat >motor_off_at_start.c <<'EOF'
#include "dragon32.h"
int main() {
    dragon32_motor_off();
    return 1;
}
EOF
cat >motor_off_at_start.py <<'EOF'
def setup(s):
    s.pia1.cr[0] |= 0x38
def check(s, ret):
    assert ret == 1, ret
    assert not s.motor()
EOF
t motor_off_at_start

cat >cas_write_blocks.c <<'EOF'
#include "dragon32.h"
unsigned char hdr[4] = {80, 82, 79, 71};
unsigned char data[3] = {1, 2, 250};
int main() {
    int a;
    int b;
    a = 1200;
    b = 34;
    dragon32_cas_write_start();
    dragon32_cas_write_block(DRAGON32_BLOCK_HEADER, &hdr[0], 4);
    dragon32_cas_write_block(DRAGON32_BLOCK_DATA, &data[0], 3);
    dragon32_cas_write_block(DRAGON32_BLOCK_EOF, &data[0], 0);
    dragon32_cas_stop();
    return a + b;
}
EOF
cat >cas_write_blocks.py <<'EOF'
IRQ_EVERY = 41
def check(s, ret):
    assert ret == 1234, ret
    assert s.cas_calls == [
        ("wrldr",),
        ("wrblk", 0, b"PROG"),
        ("wrblk", 1, bytes([1, 2, 250])),
        ("wrblk", 255, b""),
    ], s.cas_calls
    assert not s.motor()
    assert s.cpu.cc & 0x50 == 0x40, "interrupt masks not restored to BASIC's (FIRQ masked, IRQ on)"
EOF
t cas_write_blocks

cat >cas_read_blocks.c <<'EOF'
#include "dragon32.h"
unsigned char buf[255];
int main() {
    int keep;
    keep = 77;
    dragon32_cas_read_start();
    if (dragon32_cas_read_block(&buf[0]) != 0) return 2;
    if (dragon32_cas_block_type() != DRAGON32_BLOCK_DATA) return 3;
    if (dragon32_cas_block_length() != 3) return 4;
    if (buf[0] != 'A' || buf[2] != 'C') return 5;
    if (dragon32_cas_read_block(&buf[0]) != 1) return 6;
    if (dragon32_cas_block_type() != DRAGON32_BLOCK_EOF) return 7;
    if (dragon32_cas_block_length() != 0) return 8;
    dragon32_cas_stop();
    if (keep != 77) return 9;
    return 1;
}
EOF
cat >cas_read_blocks.py <<'EOF'
IRQ_EVERY = 37
def setup(s):
    s.tape = [(1, b"ABC", 0), (255, b"", 1)]
def check(s, ret):
    assert ret == 1, ret
    assert [c[0] for c in s.cas_calls] == ["casson", "rdblk", "rdblk"], s.cas_calls
    assert not s.motor()
    assert s.cpu.cc & 0x50 == 0x40, "interrupt masks not restored to BASIC's (FIRQ masked, IRQ on)"
EOF
t cas_read_blocks

# --- BASIC TIMER ---

cat >timer_counts_irqs.c <<'EOF'
#include "dragon32.h"
int main() {
    int i;
    dragon32_set_timer(0);
    i = 0;
    while (i < 300) i = i + 1;
    if (dragon32_timer() == 0) return 2;
    return 1;
}
EOF
cat >timer_counts_irqs.py <<'EOF'
IRQ_EVERY = 100
def setup(s):
    s.mem[0x0112] = 0x12
    s.mem[0x0113] = 0x34
def check(s, ret):
    assert ret == 1, ret
    assert 0 < s.timer() <= s.irqs, (s.timer(), s.irqs)
EOF
t timer_counts_irqs

cat >timer_set_and_read.c <<'EOF'
#include "dragon32.h"
int main() {
    if (dragon32_timer() != 0xABCD) return 2;
    dragon32_set_timer(1234);
    if (dragon32_timer() != 1234) return 3;
    return 1;
}
EOF
cat >timer_set_and_read.py <<'EOF'
def setup(s):
    s.mem[0x0112] = 0xAB
    s.mem[0x0113] = 0xCD
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x0112] == 0x04 and s.mem[0x0113] == 0xD2
EOF
t timer_set_and_read

echo "$pass passed"
exit $fail
