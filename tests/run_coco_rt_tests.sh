#!/usr/bin/env bash
# Tests src/rt/coco/ (coco.c, coco_input.c, coco_sound.c, coco_video.c) on tests/m6809_cpu.py
# through tests/coco_sim.py, which models the PIAs, SAM and memory map a program sees after
# Color BASIC's LOADM/EXEC, including a periodic IRQ.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the CocoSim
# before the program starts, and an optional check(s, ret) run after it halts (by default ret
# must be 1). A snippet may set IRQ_EVERY to raise an IRQ every that many instructions.
#
# Usage: tests/run_coco_rt_tests.sh [path/to/rcc]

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

LIB_DIR="$ROOT_DIR/src/rt/coco"
LIBS="coco coco_input coco_sound coco_video"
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
from coco_sim import CocoSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = CocoSim(sys.argv[1], irq_every=ns.get("IRQ_EVERY", 0))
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
#include "coco.h"
int main() {
    coco_cls();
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
#include "coco.h"
int main() {
    coco_putc(0, 0, 'A');
    coco_putc(0, 1, '0');
    coco_putc(0, 2, ' ');
    coco_putc(0, 3, '@');
    coco_putc(15, 31, '?');
    coco_putc(1, 0, 'a');
    coco_putc(1, 1, 'z');
    coco_putc(1, 2, 128 + 'B');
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
#include "coco.h"
int main() {
    coco_putraw(3, 4, 0x01);
    coco_putraw(3, 5, 0xFF);
    if (coco_getraw(3, 4) != 0x01) return 2;
    if (coco_getraw(3, 5) != 0xFF) return 3;
    if (coco_getraw(3, 6) != 0x60) return 4;
    return 1;
}
EOF
t putraw_and_getraw

cat >puts_writes_string.c <<'EOF'
#include "coco.h"
int main() {
    coco_cls();
    coco_puts(7, 9, "HELLO, WORLD!");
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
#include "coco.h"
int main() {
    coco_puts(4, 0, "Hi{");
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
#include "coco.h"
int main() {
    coco_cls();
    coco_gotoxy(2, 30);
    coco_print("ABC\nD");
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
#include "coco.h"
int main() {
    coco_cls();
    coco_puts(1, 0, "KEEP");
    coco_puts(0, 0, "GONE");
    coco_gotoxy(15, 0);
    coco_print("X\nY");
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
#include "coco.h"
int main() {
    coco_cls();
    coco_set(0, 0, 4);
    coco_set(3, 1, 2);
    coco_set(63, 31, 8);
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
#include "coco.h"
int main() {
    coco_cls();
    if (coco_point(10, 10) != -1) return 2;
    coco_set(10, 10, 3);
    coco_set(11, 10, 3);
    if (coco_point(10, 10) != 3) return 3;
    if (coco_point(10, 11) != 0) return 4;
    coco_reset(10, 10);
    if (coco_point(10, 10) != 0) return 5;
    if (coco_point(11, 10) != 3) return 6;
    coco_puts(0, 0, "A");
    coco_reset(0, 0);
    if (coco_getraw(0, 0) != 0x80) return 7;
    return 1;
}
EOF
t set_reset_point

# --- Keyboard matrix ---

cat >kbd_column_reports_rows.c <<'EOF'
#include "coco.h"
int main() {
    if (coco_kbd_column(1) != 5) return 2;
    if (coco_kbd_column(2) != 0) return 3;
    if (coco_kbd_column(7) != 64) return 4;
    if (!coco_key_down(0, 1)) return 5;
    if (coco_key_down(1, 1)) return 6;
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
#include "coco.h"
int main() {
    return coco_inkey();
}
EOF
cat >inkey_letter.py <<'EOF'
def setup(s):
    s.keys = {(3, 2)}
def check(s, ret):
    assert ret == ord('Z'), ret
EOF
t inkey_letter

cat >inkey_special_keys.c <<'EOF'
#include "coco.h"
int main() {
    return coco_inkey();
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
#include "coco.h"
int main() {
    int k;
    k = coco_inkey();
    if (k != COCO_KEY_UP) return 2;
    return 1;
}
EOF
cat >inkey_arrow_and_none.py <<'EOF'
def setup(s):
    s.keys = {(3, 3)}
EOF
t inkey_arrow_and_none

cat >inkey_none_held.c <<'EOF'
#include "coco.h"
int main() {
    if (coco_inkey() != 0) return 2;
    if (coco_any_key()) return 3;
    return 1;
}
EOF
cat >inkey_none_held.py <<'EOF'
def setup(s):
    s.keys = {(6, 7)}
EOF
t inkey_none_held

cat >inkey_shifted_symbols.c <<'EOF'
#include "coco.h"
int main() {
    return coco_inkey();
}
EOF
cat >inkey_shifted_symbols.py <<'EOF'
def setup(s):
    s.keys = {(4, 1), (6, 7)}
def check(s, ret):
    assert ret == ord('!'), ret
EOF
t inkey_shifted_symbols

cat >inkey_shift_slash.c <<'EOF'
#include "coco.h"
int main() {
    return coco_inkey();
}
EOF
cat >inkey_shift_slash.py <<'EOF'
def setup(s):
    s.keys = {(5, 7), (6, 7)}
def check(s, ret):
    assert ret == ord('?'), ret
EOF
t inkey_shift_slash

cat >inkey_ignores_fire_button.c <<'EOF'
#include "coco.h"
int main() {
    if (coco_inkey() != 'Q') return 2;
    if (!coco_button(0)) return 3;
    return 1;
}
EOF
cat >inkey_ignores_fire_button.py <<'EOF'
def setup(s):
    s.buttons = {0}
    s.keys = {(2, 1)}
EOF
t inkey_ignores_fire_button

cat >getkey_waits_for_press_and_release.c <<'EOF'
#include "coco.h"
int main() {
    return coco_getkey();
}
EOF
cat >getkey_waits_for_press_and_release.py <<'EOF'
def setup(s):
    s.keys = {(1, 0)}
    s.key_window = (20000, 40000)
def check(s, ret):
    assert ret == ord('H'), ret
    assert s.cpu.icount >= 40000, s.cpu.icount
EOF
t getkey_waits_for_press_and_release

cat >kbd_scan_survives_irq.c <<'EOF'
#include "coco.h"
int main() {
    int i;
    i = 0;
    while (i < 50) {
        if (coco_inkey() != 'M') return 2;
        i = i + 1;
    }
    return 1;
}
EOF
cat >kbd_scan_survives_irq.py <<'EOF'
IRQ_EVERY = 97
def setup(s):
    s.keys = {(1, 5)}
def check(s, ret):
    assert ret == 1, ret
    assert s.irqs > 50, s.irqs
EOF
t kbd_scan_survives_irq

# --- Joysticks and fire buttons ---

cat >joystick_reads_each_axis.c <<'EOF'
#include "coco.h"
int main() {
    if (coco_joystick(0) != 0) return 2;
    if (coco_joystick(1) != 63) return 3;
    if (coco_joystick(2) != 17) return 4;
    if (coco_joystick(3) != 40) return 5;
    return 1;
}
EOF
cat >joystick_reads_each_axis.py <<'EOF'
def setup(s):
    s.joy = [0, 63, 17, 40]
EOF
t joystick_reads_each_axis

cat >joystick_restores_mux_and_sound.c <<'EOF'
#include "coco.h"
int main() {
    coco_sound_on();
    coco_dac(21);
    if (coco_joystick(3) != 33) return 2;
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
#include "coco.h"
int main() {
    if (coco_button(0)) return 2;
    if (!coco_button(1)) return 3;
    return 1;
}
EOF
cat >buttons_read_each_side.py <<'EOF'
def setup(s):
    s.buttons = {1}
EOF
t buttons_read_each_side

cat >buttons_none_held.c <<'EOF'
#include "coco.h"
int main() {
    if (coco_button(0) || coco_button(1)) return 2;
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
#include "coco.h"
int main() {
    coco_sound_on();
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
#include "coco.h"
int main() {
    coco_sound_on();
    coco_dac(63);
    coco_dac(64 + 5);
    coco_sound_off();
    return 1;
}
EOF
cat >sound_off_and_dac_levels.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert not s.sound_enabled()
    assert [lvl for lvl, snd in s.dac_writes] == [63, 5], s.dac_writes
    assert s.pia1.out[0] & 2, "RS-232 output left at space"
EOF
t sound_off_and_dac_levels

cat >tone_square_wave.c <<'EOF'
#include "coco.h"
int main() {
    coco_tone(3, 4, 40);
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
#include "coco.h"
int main() {
    coco_tone(3, 0, 40);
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
#include "coco.h"
int main() {
    coco_video_base(COCO_GFX_PAGE);
    coco_video_mode(COCO_MODE_RG6, 1);
    if (coco_get_mode() != COCO_MODE_RG6) return 2;
    if (coco_gfx_width() != 256 || coco_gfx_height() != 192) return 3;
    return 1;
}
EOF
cat >video_mode_rg6_and_base.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vdg() == 0xF8, hex(s.vdg())
    assert s.sam_v == 6, s.sam_v
    assert s.sam_f == 7, s.sam_f
EOF
t video_mode_rg6_and_base

cat >video_mode_table.c <<'EOF'
#include "coco.h"
int main() {
    int m;
    m = 0;
    while (m < 9) {
        coco_video_mode(m, 0);
        m = m + 1;
    }
    coco_video_mode(9, 1);
    if (coco_get_mode() != 8) return 2;
    coco_video_mode(COCO_MODE_TEXT, 1);
    coco_video_base(COCO_VIDEO_BASE);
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
#include "coco.h"
int main() {
    unsigned char *pb;
    pb = (unsigned char *)COCO_PIA1_DB;
    coco_video_mode(COCO_MODE_CG3, 0);
    if ((*pb & 0xF8) != 0xC0) return 2;
    if ((*pb & 0x04) == 0) return 3;
    return 1;
}
EOF
cat >video_mode_keeps_low_bits.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.pia1.ddr[1] == 0xF8
    assert s.sam_v == 4
EOF
t video_mode_keeps_low_bits

cat >gfx_pset_two_color.c <<'EOF'
#include "coco.h"
int main() {
    coco_video_base(COCO_GFX_PAGE);
    coco_video_mode(COCO_MODE_RG6, 0);
    coco_gfx_cls(0);
    coco_gfx_pset(0, 0, 1);
    coco_gfx_pset(9, 0, 1);
    coco_gfx_pset(255, 191, 1);
    coco_gfx_pset(256, 0, 1);
    coco_gfx_pset(-1, 0, 1);
    if (coco_gfx_point(9, 0) != 1) return 2;
    if (coco_gfx_point(10, 0) != 0) return 3;
    if (coco_gfx_point(0, 192) != -1) return 4;
    return 1;
}
EOF
cat >gfx_pset_two_color.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    page = 0x0E00
    assert s.mem[page] == 0x80 and s.mem[page + 1] == 0x40, (s.mem[page], s.mem[page + 1])
    assert s.mem[page + 6143] == 0x01
    assert sum(s.mem[page:page + 6144]) == 0x80 + 0x40 + 0x01
    assert s.mem[page + 6144] == 0
EOF
t gfx_pset_two_color

cat >gfx_pset_four_color.c <<'EOF'
#include "coco.h"
int main() {
    coco_video_base(COCO_GFX_PAGE);
    coco_video_mode(COCO_MODE_CG6, 0);
    coco_gfx_cls(1);
    coco_gfx_pset(0, 0, 3);
    coco_gfx_pset(1, 0, 0);
    coco_gfx_pset(127, 191, 2);
    if (coco_gfx_point(0, 0) != 3) return 2;
    if (coco_gfx_point(2, 0) != 1) return 3;
    if (coco_gfx_point(127, 191) != 2) return 4;
    return 1;
}
EOF
cat >gfx_pset_four_color.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    page = 0x0E00
    assert s.mem[page] == 0b11000101, bin(s.mem[page])
    assert s.mem[page + 1] == 0x55
    assert s.mem[page + 6143] == 0b01010110, bin(s.mem[page + 6143])
    assert s.mem[page + 6144] == 0
EOF
t gfx_pset_four_color

cat >gfx_ignored_in_text_mode.c <<'EOF'
#include "coco.h"
int main() {
    coco_cls();
    coco_gfx_cls(1);
    coco_gfx_pset(0, 0, 1);
    if (coco_gfx_point(0, 0) != -1) return 2;
    if (coco_gfx_width() != 32) return 3;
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
#include "coco.h"
int main() {
    coco_video_base(COCO_GFX_PAGE);
    coco_video_mode(COCO_MODE_RG1, 0);
    coco_gfx_cls(1);
    coco_gfx_pset(127, 63, 0);
    return 1;
}
EOF
cat >gfx_cls_small_mode.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    page = 0x0E00
    assert all(s.mem[a] == 0xFF for a in range(page, page + 1023))
    assert s.mem[page + 1023] == 0xFE
    assert s.mem[page + 1024] == 0
    assert s.sam_v == 1 and s.vdg() == 0x90
EOF
t gfx_cls_small_mode

echo "$pass passed"
exit $fail
