#!/usr/bin/env bash
# Tests src/rt/ti994a/ and the TMS9900 code generator under it on tests/tms9900_sim.py, which
# executes the linked image and models the TI-99/4A memory map with the 32K expansion, the
# TMS9918A VDP, the sound port and the TMS9901's CRU bits (keyboard matrix, joysticks, Alpha
# Lock, cassette lines and timer).
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the TMS9900Sim
# before the program starts, and an optional check(s, ret) run after it halts (by default ret
# must be 1). A write outside RAM or the I/O ports stops the program and fails the test.
#
# Usage: tests/run_ti994a_rt_tests.sh [path/to/rcc]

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

LIB_DIR="$ROOT_DIR/src/rt/ti994a"
LIBS="ti994a ti994a_font ti994a_video ti994a_bitmap ti994a_cru ti994a_sound"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$LIB_DIR"/*.h "$LIB_DIR"/*.c .

fail=0
pass=0

for lib in $LIBS; do
    if "$RCC" --target=tms9900 --format=coff --out="$lib.o" "$lib.c" >"$lib.log" 2>&1 \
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
from tms9900_sim import TMS9900Sim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = TMS9900Sim(open(sys.argv[1], "rb").read(), machine="ti994a",
               vblank_every=ns.get("VBLANK_EVERY", 0))
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME LIB...: builds NAME.c, links it with the named library objects, and runs NAME.py's
# snippet on the result.
t() {
    local name="$1"
    shift
    [ -f "$name.py" ] || : >"$name.py"
    local objs=""
    for lib in "$@"; do objs="$objs $lib.o"; done
    # shellcheck disable=SC2086
    if "$RCC" --target=tms9900 --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=tms9900 --format=raw --out="$name.flat" "$name.o" $objs >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        sed 's/^/    /' "$name.log"
        fail=1
    fi
}

CORE="ti994a ti994a_font"

# --- Code generation the library depends on ----------------------------------------------

cat >cg_signed_compare.c <<'EOF'
int one = 1;
int m3 = -3;
int main() {
    return (one < 2) + (m3 < one) * 2 + (one > m3) * 4 + (m3 <= m3) * 8 + (m3 >= one) * 16
           + (one <= m3) * 32 + (one >= one) * 64;
}
EOF
cat >cg_signed_compare.py <<'EOF'
def check(s, ret):
    assert ret == 1 + 2 + 4 + 8 + 64, ret
EOF
t cg_signed_compare

cat >cg_unsigned_compare.c <<'EOF'
unsigned int big = 40000;
unsigned int one = 1;
int main() {
    return (big > one) + (one < big) * 2 + (big <= one) * 4 + (big >= big) * 8 + (one >= big) * 16
           + (one <= one) * 32;
}
EOF
cat >cg_unsigned_compare.py <<'EOF'
def check(s, ret):
    assert ret == 1 + 2 + 8 + 32, ret
EOF
t cg_unsigned_compare

cat >cg_signed_divide.c <<'EOF'
int m7 = -7;
int m3 = -3;
int two = 2;
int main() {
    return m7 / two == -3 && m7 % two == -1 && 7 / m3 == -2 && m7 / m3 == 2 && 7 % m3 == 1;
}
EOF
t cg_signed_divide

cat >cg_signed_divide_loop.c <<'EOF'
int main() {
    int i;
    int sum;
    sum = 0;
    for (i = -20; i < 20; i = i + 3) sum = sum + i / 4 + i % 4;
    return sum;
}
EOF
cat >cg_signed_divide_loop.py <<'EOF'
def check(s, ret):
    def cdiv(a, b):
        q = abs(a) // abs(b)
        return q if (a < 0) == (b < 0) else -q
    want = sum(cdiv(i, 4) + (i - 4 * cdiv(i, 4)) for i in range(-20, 20, 3))
    assert ret == want, (ret, want)
EOF
t cg_signed_divide_loop

cat >cg_shift_by_zero.c <<'EOF'
int zero = 0;
int five = 5;
int main() { return (five << zero) + (five >> zero) * 10 + (128 >> (zero & 7)) * 100; }
EOF
cat >cg_shift_by_zero.py <<'EOF'
def check(s, ret):
    assert ret == 5 + 50 + 12800, ret
EOF
t cg_shift_by_zero

cat >cg_shift_variable.c <<'EOF'
int n = 3;
int m40 = -40;
unsigned int u = 40000;
int main() { return (1 << n) == 8 && (m40 >> n) == -5 && (u >> n) == 5000u && (128 >> (n + 4)) == 1; }
EOF
t cg_shift_variable

cat >cg_long_branch.c <<'EOF'
int v = 1;
int main() {
    int a;
    a = 0;
    if (v) {
        a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v;
        a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v;
        a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v;
        a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v;
    } else {
        a = 99;
    }
    return a;
}
EOF
cat >cg_long_branch.py <<'EOF'
def check(s, ret):
    assert ret == 32, ret
EOF
t cg_long_branch

cat >cg_long_loop.c <<'EOF'
int v = 1;
int main() {
    int a;
    int i;
    a = 0;
    i = 0;
    while (i < 3 && v) {
        a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v;
        a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v;
        a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v;
        a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v; a = a + v;
        if (a > 1000) break;
        i = i + 1;
    }
    return a + (i == 3 || a < 0 ? 1000 : 0);
}
EOF
cat >cg_long_loop.py <<'EOF'
def check(s, ret):
    assert ret == 1096, ret
EOF
t cg_long_loop

# --- VDP and text (ti994a.lib, ti994a_font.lib) ---------------------------------------------

cat >init_text.c <<'EOF'
#include "ti994a.h"
int main() { ti_vdp_init_text_mode(); return ti_vdp_reg1() == 192 && ti_text_cols() == 32; }
EOF
cat >init_text.py <<'EOF'
def setup(s):
    s.vdp.vram[0x1800:0x1B00] = b"Q" * 768
def check(s, ret):
    assert ret == 1, ret
    assert s.vdp.regs == [0, 0xC0, 6, 0x80, 0, 0x36, 7, 1], s.vdp.regs
    assert s.vdp.vram[0x2000:0x2020] == b"\xf0" * 32
    assert s.vdp.vram[0x1800:0x1B00] == b"Q" * 768, "init touched the name table"
EOF
t init_text $CORE

cat >font.c <<'EOF'
#include "ti994a.h"
int main() { ti_vdp_init_text_mode(); return 1; }
EOF
cat >font.py <<'EOF'
# Glyphs from font8x8_basic (public domain), rows bit-reversed so bit 7 is the leftmost pixel.
A = [0x30, 0x78, 0xCC, 0xCC, 0xFC, 0xCC, 0xCC, 0x00]
ZERO = [0x7C, 0xC6, 0xCE, 0xDE, 0xF6, 0xE6, 0x7C, 0x00]
def check(s, ret):
    v = s.vdp.vram
    assert list(v[ord("A") * 8:ord("A") * 8 + 8]) == A, list(v[ord("A") * 8:ord("A") * 8 + 8])
    assert list(v[ord("0") * 8:ord("0") * 8 + 8]) == ZERO
    assert v[32 * 8:33 * 8] == bytes(8), "space isn't blank"
    assert v[0:32 * 8] == bytes(32 * 8), "tiles below 32 were written"
    assert all(any(v[c * 8:c * 8 + 8]) for c in range(33, 127)), "a printable glyph is blank"
    assert v[127 * 8:128 * 8] == bytes(8)
EOF
t font $CORE

cat >puts.c <<'EOF'
#include "ti994a.h"
int main() {
    ti_vdp_init_text_mode();
    ti_cls();
    ti_puts(2, 10, "HI!");
    ti_puts(23, 30, "AB");
    ti_putc(5, 7, 'X');
    return 1;
}
EOF
cat >puts.py <<'EOF'
def check(s, ret):
    nt = s.vdp.vram[0x1800:0x1B00]
    assert nt[2 * 32:3 * 32] == b" " * 10 + b"HI!" + b" " * 19
    assert nt[23 * 32 + 30:] == b"AB"
    assert nt[5 * 32 + 7] == ord("X")
    assert nt.count(b" ") == 768 - 6
EOF
t puts $CORE

cat >cls.c <<'EOF'
#include "ti994a.h"
int main() { ti_vdp_init_text_mode(); ti_cls(); return 1; }
EOF
cat >cls.py <<'EOF'
def setup(s):
    s.vdp.vram[0x1700:0x1C00] = b"Q" * 0x500
def check(s, ret):
    assert s.vdp.vram[0x1800:0x1B00] == b" " * 768
    assert s.vdp.vram[0x17FF] == ord("Q") and s.vdp.vram[0x1B00] == ord("Q")
EOF
t cls $CORE

cat >text40.c <<'EOF'
#include "ti994a.h"
int main() {
    ti_vdp_init_text40_mode(TI_WHITE, TI_DARK_BLUE);
    ti_cls();
    ti_puts(1, 38, "OK");
    return ti_text_cols();
}
EOF
cat >text40.py <<'EOF'
def check(s, ret):
    assert ret == 40, ret
    assert s.vdp.regs[1] == 0xD0, hex(s.vdp.regs[1])
    assert s.vdp.regs[7] == 0xF4, hex(s.vdp.regs[7])
    nt = s.vdp.vram[0x1800:0x1800 + 960]
    assert nt[40 + 38:40 + 40] == b"OK"
    assert nt.count(b" ") == 958
    assert s.vdp.vram[0x1800 + 960] == 0
    assert any(s.vdp.vram[ord("K") * 8:ord("K") * 8 + 8])
EOF
t text40 $CORE

cat >vram_block.c <<'EOF'
#include "ti994a.h"
unsigned char src[4] = {1, 2, 3, 250};
unsigned char dst[4];
int main() {
    ti_vdp_write(4096, &src[0], 4);
    ti_vdp_fill(4100, 7, 3);
    ti_vdp_read(4096, &dst[0], 4);
    return dst[0] == 1 && dst[3] == 250;
}
EOF
cat >vram_block.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vdp.vram[4096:4104] == bytes([1, 2, 3, 250, 7, 7, 7, 0])
EOF
t vram_block $CORE

cat >display.c <<'EOF'
#include "ti994a.h"
int main() {
    unsigned char on;
    ti_vdp_init_text40_mode(TI_WHITE, TI_BLACK);
    on = ti_vdp_reg1();
    ti_display_off();
    ti_set_backdrop(TI_DARK_RED);
    return on == 208 && ti_vdp_reg1() == 144;
}
EOF
cat >display.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vdp.regs[1] == 0x90 and s.vdp.regs[7] == 0xF6, s.vdp.regs
EOF
t display $CORE

cat >wait_frame.c <<'EOF'
#include "ti994a.h"
int main() {
    ti_interrupts_off();
    ti_vdp_wait_frame();
    return (ti_vdp_read_status() & TI_VDP_FRAME) == 0;
}
EOF
cat >wait_frame.py <<'EOF'
VBLANK_EVERY = 500
def check(s, ret):
    assert ret == 1, ret
    assert s.steps >= 500
EOF
t wait_frame $CORE

# --- Tiles and sprites (ti994a_video.lib) --------------------------------------------------

cat >tiles.c <<'EOF'
#include "ti994a.h"
unsigned char smile[8] = {60, 66, 165, 129, 165, 153, 66, 60};
int main() {
    ti_set_tile_colors(4, TI_LIGHT_RED, TI_DARK_BLUE);
    ti_set_tile_colors(35, TI_WHITE, TI_BLACK);
    ti_set_tile_pattern(200, &smile[0]);
    return 1;
}
EOF
cat >tiles.py <<'EOF'
def check(s, ret):
    v = s.vdp.vram
    assert v[0x2004] == 0x94 and v[0x2005] == 0
    assert v[0x2003] == 0xF1, "group 35 must wrap to group 3"
    assert v[200 * 8:201 * 8] == bytes([60, 66, 165, 129, 165, 153, 66, 60])
EOF
t tiles $CORE ti994a_video

cat >sprites.c <<'EOF'
#include "ti994a.h"
unsigned char block[8] = {255, 129, 129, 129, 129, 129, 129, 255};
int main() {
    ti_vdp_init_text_mode();
    ti_sprite_pattern(3, &block[0], 8);
    ti_sprite_set(0, 100, 50, 3, TI_LIGHT_GREEN);
    ti_sprite_set(33, 10, 20, 3, TI_WHITE + TI_SPRITE_EARLY_CLOCK);
    ti_sprite_move(0, 120, 60);
    ti_sprite_end(2);
    ti_sprite_size(1, 1);
    return ti_vdp_reg1();
}
EOF
cat >sprites.py <<'EOF'
def check(s, ret):
    v = s.vdp.vram
    assert v[0x1B00:0x1B04] == bytes([60, 120, 3, 3]), list(v[0x1B00:0x1B04])
    assert v[0x1B04:0x1B08] == bytes([20, 10, 3, 0x8F]), "sprite 33 must wrap to sprite 1"
    assert v[0x1B08] == 208
    assert v[0x3800 + 24:0x3800 + 32] == bytes([255, 129, 129, 129, 129, 129, 129, 255])
    assert ret == 0xC3 and s.vdp.regs[1] == 0xC3, hex(ret)
EOF
t sprites $CORE ti994a_video

# --- Bitmap and Multicolor (ti994a_bitmap.lib) -----------------------------------------------

cat >bitmap.c <<'EOF'
#include "ti994a.h"
int main() {
    ti_vdp_init_bitmap_mode(TI_WHITE, TI_BLACK);
    ti_plot(0, 0, TI_LIGHT_RED);
    ti_plot(9, 10, TI_CYAN);
    ti_plot(255, 191, TI_WHITE);
    ti_plot(3, 192, TI_WHITE);
    ti_unplot(9, 10);
    return ti_point(0, 0) && !ti_point(9, 10) && ti_point(255, 191) && !ti_point(1, 0);
}
EOF
cat >bitmap.py <<'EOF'
def check(s, ret):
    v = s.vdp.vram
    assert ret == 1, ret
    assert s.vdp.regs[0] == 2 and s.vdp.regs[1] == 0xC0 and s.vdp.regs[3] == 0xFF and s.vdp.regs[4] == 3
    assert v[0x1800:0x1900] == bytes(range(256)) and v[0x1A00:0x1B00] == bytes(range(256))
    assert v[0] == 0x80, hex(v[0])
    assert v[0x2000] == 0x91, hex(v[0x2000])
    off = (8 << 5) + 8 + 2
    assert v[off] == 0 and v[0x2000 + off] == 0x71, (v[off], hex(v[0x2000 + off]))
    last = (184 << 5) + 248 + 7
    assert v[last] == 0x01 and v[0x2000 + last] == 0xF1
    assert sum(1 for b in v[0:0x1800] if b) == 2
EOF
t bitmap $CORE ti994a_bitmap

cat >multicolor.c <<'EOF'
#include "ti994a.h"
int main() {
    ti_vdp_init_multicolor_mode(TI_BLACK);
    ti_mc_plot(0, 0, TI_LIGHT_RED);
    ti_mc_plot(1, 0, TI_CYAN);
    ti_mc_plot(63, 47, TI_WHITE);
    ti_mc_plot(10, 13, TI_MAGENTA);
    ti_mc_plot(64, 0, TI_WHITE);
    return ti_mc_point(0, 0) == TI_LIGHT_RED && ti_mc_point(1, 0) == TI_CYAN
           && ti_mc_point(63, 47) == TI_WHITE && ti_mc_point(10, 13) == TI_MAGENTA
           && ti_mc_point(11, 13) == TI_BLACK;
}
EOF
cat >multicolor.py <<'EOF'
def mc_offset(x, y):
    # The tile row holding block row y is y // 2; its name is (tile_row // 4) * 32 + x // 2;
    # byte (tile_row % 4) * 2 + y % 2 within that name's 8 pattern bytes.
    tile_row = y // 2
    name = (tile_row // 4) * 32 + x // 2
    return name * 8 + (tile_row % 4) * 2 + (y % 2)
def check(s, ret):
    v = s.vdp.vram
    assert ret == 1, ret
    assert s.vdp.regs[1] == 0xC8, hex(s.vdp.regs[1])
    nt = v[0x1800:0x1B00]
    for r in range(24):
        assert nt[r * 32:r * 32 + 32] == bytes(range((r // 4) * 32, (r // 4) * 32 + 32)), r
    assert v[mc_offset(0, 0)] == 0x97, hex(v[mc_offset(0, 0)])
    assert v[mc_offset(63, 47)] == 0x1F
    assert v[mc_offset(10, 13)] == 0xD1
    assert v[mc_offset(2, 0)] == 0x11
EOF
t multicolor $CORE ti994a_bitmap

# --- CRU bits, keyboard, joysticks (ti994a_cru.lib) -------------------------------------------

cat >cru_bits.c <<'EOF'
#include "ti994a.h"
int main() {
    ti_cru_write_bit(23, 1);
    ti_cru_write_bit(24, 0);
    ti_cru_write_bit(2048, 1);
    return ti_cru_read_bit(23) * 10 + ti_cru_read_bit(24) + ti_cru_read_bit(4000) * 100;
}
EOF
cat >cru_bits.py <<'EOF'
def check(s, ret):
    assert ret == 110, ret
    assert (2048, 1) in s.cru_writes and (23, 1) in s.cru_writes and (24, 0) in s.cru_writes
    assert s.psi.outputs[7] == 1 and s.psi.outputs[8] == 0
EOF
t cru_bits ti994a_cru

cat >key_row.c <<'EOF'
#include "ti994a.h"
int main() {
    unsigned char a;
    unsigned char b;
    ti_key_select_column(3);
    a = ti_key_row();
    ti_key_select_column(5);
    b = ti_key_row();
    return (a << 8) | b;
}
EOF
cat >key_row.py <<'EOF'
def setup(s):
    s.psi.keys = {(3, 0), (3, 6), (5, 7)}  # M, R, Z
def check(s, ret):
    assert (ret >> 8) & 255 == 0xFF & ~0x41, hex(ret)
    assert ret & 255 == 0x7F, hex(ret)
    assert s.psi.column() == 5 and s.psi.outputs[5] == 1 and not s.psi.clock_mode
EOF
t key_row ti994a_cru

cat >any_key.c <<'EOF'
#include "ti994a.h"
int main() { return ti_any_key_down() * 10 + ti_key_down(4, 2) * 2 + ti_key_down(4, 3); }
EOF
cat >any_key.py <<'EOF'
def setup(s):
    s.psi.keys = {(4, 2)}  # Y
def check(s, ret):
    assert ret == 12, ret
EOF
t any_key ti994a_cru

cat >no_key.c <<'EOF'
#include "ti994a.h"
int main() { return ti_any_key_down() == 0 && ti_key_ascii() == 0 && ti_key_modifiers() == 0; }
EOF
cat >no_key.py <<'EOF'
def setup(s):
    s.psi.joysticks = [31, 31]
EOF
t no_key ti994a_cru

cat >key_ascii.c <<'EOF'
#include "ti994a.h"
int main() { return ti_key_ascii(); }
EOF
cat >key_ascii_plain.py <<'EOF'
def setup(s):
    s.psi.keys = {(5, 5)}  # A
def check(s, ret):
    assert ret == ord("a"), ret
EOF
cp key_ascii.c key_ascii_plain.c
t key_ascii_plain ti994a_cru

cat >key_ascii_shift.py <<'EOF'
def setup(s):
    s.psi.keys = {(0, 5), (5, 4)}  # SHIFT + 1
def check(s, ret):
    assert ret == ord("!"), ret
EOF
cp key_ascii.c key_ascii_shift.c
t key_ascii_shift ti994a_cru

cat >key_ascii_alpha.py <<'EOF'
def setup(s):
    s.psi.keys = {(2, 6), (1, 3)}  # E and 9
    s.psi.alpha_lock = True
def check(s, ret):
    assert ret == ord("9"), "column 1 (9) scans before column 2 (E), and Alpha Lock leaves digits"
EOF
cp key_ascii.c key_ascii_alpha.c
t key_ascii_alpha ti994a_cru

cat >key_ascii_alpha_letter.py <<'EOF'
def setup(s):
    s.psi.keys = {(2, 6)}  # E
    s.psi.alpha_lock = True
def check(s, ret):
    assert ret == ord("E"), ret
EOF
cp key_ascii.c key_ascii_alpha_letter.c
t key_ascii_alpha_letter ti994a_cru

cat >key_ascii_enter.py <<'EOF'
def setup(s):
    s.psi.keys = {(0, 2), (0, 4)}  # Enter with FCTN
def check(s, ret):
    assert ret == 13, ret
EOF
cp key_ascii.c key_ascii_enter.c
t key_ascii_enter ti994a_cru

cat >modifiers.c <<'EOF'
#include "ti994a.h"
int main() { return ti_key_modifiers() * 10 + ti_alpha_lock(); }
EOF
cat >modifiers.py <<'EOF'
def setup(s):
    s.psi.keys = {(0, 6), (0, 5)}  # CTRL + SHIFT
    s.psi.alpha_lock = True
def check(s, ret):
    assert ret == (2 + 4 + 8) * 10 + 1, ret
    assert s.psi.outputs[5] == 1, "Alpha Lock request left on"
EOF
t modifiers ti994a_cru

cat >alpha_off.c <<'EOF'
#include "ti994a.h"
int main() { return ti_alpha_lock() * 10 + ti_key_modifiers(); }
EOF
cat >alpha_off.py <<'EOF'
def setup(s):
    s.psi.keys = {(1, 4)}  # 2, column 1's INT7 key: not seen with column 0 selected
def check(s, ret):
    assert ret == 0, ret
EOF
t alpha_off ti994a_cru

cat >joystick.c <<'EOF'
#include "ti994a.h"
int main() { return ti_joystick(0) * 100 + ti_joystick(1); }
EOF
cat >joystick.py <<'EOF'
def setup(s):
    s.psi.joysticks = [16 | 1, 2]  # player 0 up + fire, player 1 left
    s.psi.keys = {(5, 0), (0, 1)}
def check(s, ret):
    assert ret == 17 * 100 + 2, ret
    assert s.psi.column() == 7
EOF
t joystick ti994a_cru

cat >joystick_diag.c <<'EOF'
#include "ti994a.h"
int main() { return ti_joystick(1) == (TI_JOY_DOWN | TI_JOY_RIGHT) && ti_joystick(0) == 0; }
EOF
cat >joystick_diag.py <<'EOF'
def setup(s):
    s.psi.joysticks = [0, 8 | 4]
EOF
t joystick_diag ti994a_cru

# --- Cassette and timer (ti994a_cru.lib) ------------------------------------------------------

cat >cassette.c <<'EOF'
#include "ti994a.h"
int main() {
    ti_cassette_motor(1, 1);
    ti_cassette_motor(2, 1);
    ti_cassette_motor(2, 0);
    ti_cassette_audio_gate(1);
    ti_cassette_write(1);
    ti_cassette_write(0);
    ti_cassette_write(1);
    return 1;
}
EOF
cat >cassette.py <<'EOF'
def check(s, ret):
    o = s.psi.outputs
    assert o[6] == 1 and o[7] == 0 and o[8] == 1 and o[9] == 1, o
    assert s.psi.tape_out_writes == [1, 0, 1]
EOF
t cassette ti994a_cru

cat >cassette_read.c <<'EOF'
#include "ti994a.h"
int main() { return ti_cassette_read(); }
EOF
cat >cassette_read.py <<'EOF'
def setup(s):
    s.psi.tape_in = 1
def check(s, ret):
    assert ret == 1, ret
EOF
t cassette_read ti994a_cru
cat >cassette_read_low.py <<'EOF'
def check(s, ret):
    assert ret == 0, ret
EOF
cp cassette_read.c cassette_read_low.c
t cassette_read_low ti994a_cru

cat >timer.c <<'EOF'
#include "ti994a.h"
int main() {
    unsigned int a;
    unsigned int b;
    ti_timer_start(12000);
    a = ti_timer_read();
    b = ti_timer_read();
    return a <= 12000 && b < a && a > 11000;
}
EOF
cat >timer.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.psi.clock_register == 12000 and not s.psi.clock_mode
EOF
t timer ti994a_cru

cat >timer_bits.c <<'EOF'
#include "ti994a.h"
int main() { ti_timer_start(16383); ti_timer_start(5); return ti_timer_read() <= 5; }
EOF
cat >timer_bits.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.psi.clock_register == 5, s.psi.clock_register
EOF
t timer_bits ti994a_cru

# --- Sound (ti994a_sound.lib) -----------------------------------------------------------------

cat >sound_bytes.c <<'EOF'
#include "ti994a.h"
int main() {
    ti_sound_tone(0, 254);
    ti_sound_tone(2, 1023);
    ti_sound_volume(1, 4);
    ti_sound_noise(1, TI_NOISE_TONE2);
    ti_sound_noise(0, TI_NOISE_FAST);
    ti_sound_off();
    return 1;
}
EOF
cat >sound_bytes.py <<'EOF'
def check(s, ret):
    want = [0x80 | 14, 254 >> 4, 0xC0 | 15, 63, 0x90 | 0x20 | 4, 0xE7, 0xE0, 0x9F, 0xBF, 0xDF, 0xFF]
    assert s.sound == want, [hex(b) for b in s.sound]
EOF
t sound_bytes $CORE ti994a_sound

cat >sound_period.c <<'EOF'
#include "ti994a.h"
unsigned int hz[9] = {0, 50, 109, 110, 262, 440, 1000, 20000, 65535};
unsigned int got[9];
int main() {
    int i;
    for (i = 0; i < 9; i = i + 1) got[i] = ti_sound_period(hz[i]);
    return 1;
}
EOF
cat >sound_period.py <<'EOF'
def check(s, ret):
    # got[] follows hz[] in RAM; find it through the image's own hz[] contents.
    hz = [0, 50, 109, 110, 262, 440, 1000, 20000, 65535]
    pattern = b"".join(h.to_bytes(2, "big") for h in hz)
    at = bytes(s.mem).index(pattern)
    got = [int.from_bytes(s.mem[at + 18 + 2 * i:at + 20 + 2 * i], "big") for i in range(9)]
    def want(h):
        if h < 110:
            return 1023
        return max(1, min(1023, (111861 + h // 2) // h))
    assert got == [want(h) for h in hz], (got, [want(h) for h in hz])
EOF
t sound_period $CORE ti994a_sound

# --- Example program ----------------------------------------------------------------------------

if make -s -C "$ROOT_DIR/examples/tms9900-ti994a" BUILD_DIR="$tmpdir/example" RCC="$RCC" \
        >example.log 2>&1 \
    && cat >example.py <<'EOF'
def check(s, ret):
    text = bytes(s.vdp.vram[0x1800:0x1B00])
    assert b"HELLO" in text.upper(), text
EOF
then
    if python3 drive.py "$tmpdir/example/main.raw" example.py "$SCRIPT_DIR" >>example.log 2>&1; then
        echo "PASS example_runs"
        pass=$((pass + 1))
    else
        echo "FAIL example_runs"
        sed 's/^/    /' example.log
        fail=1
    fi
else
    echo "FAIL example_builds"
    sed 's/^/    /' example.log
    fail=1
fi

echo "$pass passed"
exit $fail
