#!/usr/bin/env bash
# Tests src/rt/apple2/ (apple2.c, apple2_prodos.c, basic_apple2.c,
# pascal_apple2.c) on py65's
# 6502 core through tests/apple2_sim.py: Monitor/Applesoft ROM entry points
# are traps that log the registers and model what the routine does to
# memory, $C000-$C07F is a soft-switch model, and $BF00 is a model of the
# ProDOS 8 MLI over an in-memory volume /TEST.
#
# Each test is a C (or BASIC/Pascal) program plus a Python snippet: an
# optional setup(s) run on the Apple2Sim before the program starts, and an
# optional check(s, ret) run after it halts (by default ret must be 1).
#
# Usage: tests/run_apple2_rt_tests.sh [path/to/rcc]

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
if ! python3 -c "import py65" >/dev/null 2>&1; then
    echo "py65 not found - install it (e.g. 'pip install py65')" >&2
    exit 1
fi

APPLE2_DIR="$ROOT_DIR/src/rt/apple2"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$APPLE2_DIR"/*.h "$APPLE2_DIR"/*.c .

fail=0
pass=0

# Library builds must be warning-free.
for lib in apple2 apple2_prodos basic_apple2 pascal_apple2; do
    if "$RCC" --target=6502 --format=coff "$lib.c" >"$lib.log" 2>&1 && [ ! -s "$lib.log" ]; then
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
sys.path.insert(0, sys.argv[3])
from apple2_sim import Apple2Sim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = Apple2Sim(sys.argv[1])
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME [EXTRA_LIBS...]: builds NAME.c (or NAME.bas / NAME.pas), links it
# with apple2.o plus any extra objects at $0800, and runs NAME.py's snippet.
t() {
    local name="$1"
    shift
    local src="$name.c"
    [ -f "$name.bas" ] && src="$name.bas"
    [ -f "$name.pas" ] && src="$name.pas"
    local objs=(build/apple2.o)
    for lib in "$@"; do objs+=("build/$lib.o"); done
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=6502 --format=coff "$src" >"$name.log" 2>&1 \
        && "$RCC" --link --target=6502 --format=raw --base='$0800' --out="$name.flat" \
            "build/$name.o" "${objs[@]}" >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        sed 's/^/    /' "$name.log"
        fail=1
    fi
}

cat >t.h <<'EOF'
#include "apple2.h"
#include "apple2_prodos.h"
unsigned char *t_p;
unsigned char peek(unsigned int a) {
    t_p = (unsigned char *)a;
    return t_p[0];
}
void poke(unsigned int a, unsigned char v) {
    t_p = (unsigned char *)a;
    t_p[0] = v;
}
EOF

# --- Cursor positioning: TABV, not VTAB ($FC22 ignores A and reads CV) -------

cat >vtab_tabv.c <<'EOF'
#include "t.h"
int main() {
    a2_vtab(10);
    if (peek(37) != 10) return 2;
    return 1;
}
EOF
cat >vtab_tabv.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.names() == ["TABV"], s.names()
    assert s.entries("TABV")[0][0] == 10
EOF
t vtab_tabv

cat >vtab_gotoxy.c <<'EOF'
#include "t.h"
int main() {
    a2_gotoxy(7, 3);
    if (a2_cursor_col() != 7) return 2;
    if (a2_cursor_row() != 3) return 3;
    a2_vtab(23);
    if (a2_cursor_row() != 23) return 4;
    return 1;
}
EOF
cat >vtab_gotoxy.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [e[0] for e in s.entries("TABV")] == [3, 23]
EOF
t vtab_gotoxy

# --- MOVE/VFY index (A1L),Y and (A4L),Y, so Y must be 0 -----------------------

cat >move_y_zero.c <<'EOF'
#include "t.h"
unsigned char src[8];
unsigned char dst[8];
int main() {
    unsigned char i;
    for (i = 0; i < 8; i = i + 1) src[i] = i + 40;
    a2_move(a2_addr(&src[0]), a2_addr(&src[7]), a2_addr(&dst[0]));
    for (i = 0; i < 8; i = i + 1) {
        if (dst[i] != i + 40) return 10 + i;
    }
    return 1;
}
EOF
cat >move_y_zero.py <<'EOF'
def setup(s):
    s.mpu.y = 0x55
def check(s, ret):
    assert ret == 1, ret
    assert s.entries("MOVE")[0][2] == 0, s.entries("MOVE")
EOF
t move_y_zero

cat >move_verify.c <<'EOF'
#include "t.h"
int main() {
    a2_move(4096, 4098, 8192);
    a2_verify(12288, 12543, 16384);
    return 1;
}
EOF
cat >move_verify.py <<'EOF'
def setup(s):
    for i in range(3):
        s.mem[4096 + i] = 7 * (i + 1)
def check(s, ret):
    assert ret == 1, ret
    assert [s.mem[8192 + i] for i in range(3)] == [7, 14, 21]
    assert s.entries("MOVE")[0][2] == 0 and s.entries("VFY")[0][2] == 0
    assert s.a1_a2_a4("MOVE") == [(4096, 4098, 8192)]
    assert s.a1_a2_a4("VFY") == [(12288, 12543, 16384)]
EOF
t move_verify

# --- KEYIN stores A at (BASL),CH, so A must be the character already there ----

cat >keyin_cursor_char.c <<'EOF'
#include "t.h"
int main() {
    return a2_keyin();
}
EOF
cat >keyin_cursor_char.py <<'EOF'
def setup(s):
    s.mem[0x24] = 5
    s.mem[0x28], s.mem[0x29] = 0x00, 0x04
    s.mem[0x405] = 0xC1
    s.keys = [ord("Q")]
def check(s, ret):
    assert ret == 0xD1, ret
    assert s.mem[0x405] == 0xC1, hex(s.mem[0x405])
    a, x, y = s.entries("KEYIN")[0]
    assert a == 0xC1 and y == 5, (a, y)
EOF
t keyin_cursor_char

cat >keyin_second_row.c <<'EOF'
#include "t.h"
int main() {
    unsigned char k;
    k = a2_keyin();
    if (k != 0xDA) return 2;
    if (peek(0x48C) != 0x2E) return 3;
    return 1;
}
EOF
cat >keyin_second_row.py <<'EOF'
def setup(s):
    s.mem[0x24] = 12
    s.mem[0x28], s.mem[0x29] = 0x80, 0x04
    s.mem[0x48C] = 0x2E
    s.keys = [ord("Z")]
def check(s, ret):
    assert ret == 1, ret
    assert s.entries("KEYIN")[0][2] == 12
EOF
t keyin_second_row

# --- HCOLOR= stores Applesoft's color bit pattern, not the color number ---------

cat >hcolor_table.c <<'EOF'
#include "t.h"
unsigned char want[8] = {0, 42, 85, 127, 128, 170, 213, 255};
int main() {
    unsigned char c;
    for (c = 0; c < 8; c = c + 1) {
        a2_hcolor(c);
        if (peek(228) != want[c]) return 10 + c;
    }
    return 1;
}
EOF
t hcolor_table

cat >hcolor_masks.c <<'EOF'
#include "t.h"
int main() {
    a2_hcolor(11);
    if (peek(228) != 127) return 2;
    a2_hcolor(255);
    if (peek(228) != 255) return 3;
    a2_hcolor(13);
    if (peek(228) != 170) return 4;
    return 1;
}
EOF
t hcolor_masks

# --- GETLN writes $200-$2FF, the bottom of the frame stack ----------------------

cat >getln_keeps_frames.c <<'EOF'
#include "t.h"
int main() {
    int a;
    int b;
    long c;
    a = 1234;
    b = -5;
    c = 70000L;
    a2_getln();
    if (a != 1234 || b != -5 || c != 70000L) return 2;
    if (a2_getln_char(0) != 'X' || a2_getln_char(39) != 'Y') return 3;
    if (a2_getln_char(40) != 13) return 4;
    return 1;
}
EOF
cat >getln_keeps_frames.py <<'EOF'
def setup(s):
    s.lines = ["X" + "-" * 38 + "Y"]
EOF
t getln_keeps_frames

cat >getln_keeps_nested.c <<'EOF'
#include "t.h"
int inner(int depth) {
    char buf[20];
    int i;
    for (i = 0; i < 20; i = i + 1) buf[i] = i * 3;
    a2_getln1();
    for (i = 0; i < 20; i = i + 1) {
        if (buf[i] != i * 3) return 0;
    }
    return depth + (a2_getln_char(2) == 'C');
}
int main() {
    if (inner(5) != 6) return 2;
    if (peek(512) != 0 && peek(512) == 0xC1) return 3;
    return 1;
}
EOF
cat >getln_keeps_nested.py <<'EOF'
def setup(s):
    s.lines = ["ABC" * 60]
EOF
t getln_keeps_nested

# --- Text output -------------------------------------------------------------

cat >text_out_one.c <<'EOF'
#include "t.h"
int main() {
    a2_crout1();
    a2_prntax(4779);
    a2_prblnk();
    a2_prbl2(5);
    a2_prerr();
    return 1;
}
EOF
cat >text_out_one.py <<'EOF'
def check(s, ret):
    assert ret == 1
    assert s.names() == ["CROUT1", "PRNTAX", "PRBLNK", "PRBL2", "PRERR"], s.names()
    assert s.entries("PRNTAX")[0][:2] == (0x12, 0xAB)
    assert s.entries("PRBL2")[0][1] == 5
EOF
t text_out_one

cat >text_out_two.c <<'EOF'
#include "t.h"
int main() {
    a2_prntax(-256);
    a2_prbl2(0);
    a2_prerr();
    a2_crout1();
    a2_prblnk();
    a2_prntax(1);
    return 1;
}
EOF
cat >text_out_two.py <<'EOF'
def check(s, ret):
    assert ret == 1
    assert s.names() == ["PRNTAX", "PRBL2", "PRERR", "CROUT1", "PRBLNK", "PRNTAX"], s.names()
    assert [e[:2] for e in s.entries("PRNTAX")] == [(0xFF, 0x00), (0x00, 0x01)]
    assert s.entries("PRBL2")[0][1] == 0
EOF
t text_out_two

cat >getln_prompt_z.c <<'EOF'
#include "t.h"
int main() {
    a2_set_prompt('>');
    if (peek(51) != 190) return 2;
    a2_getlnz();
    if (a2_getln_char(0) != 'H' || a2_getln_char(4) != 'O') return 3;
    if (a2_getln_char(5) != 13) return 4;
    return 1;
}
EOF
cat >getln_prompt_z.py <<'EOF'
def setup(s):
    s.lines = ["HELLO"]
def check(s, ret):
    assert ret == 1, ret
    assert "GETLNZ" in s.names()
EOF
t getln_prompt_z

cat >getln_one_and_plain.c <<'EOF'
#include "t.h"
int main() {
    a2_set_prompt('?');
    if (peek(51) != 191) return 2;
    a2_getln1();
    if (a2_getln_char(0) != 'A' || a2_getln_char(1) != 'B' || a2_getln_char(2) != 13) return 3;
    a2_getln();
    if (a2_getln_char(0) != 13) return 4;
    return 1;
}
EOF
cat >getln_one_and_plain.py <<'EOF'
def setup(s):
    s.lines = ["AB", ""]
def check(s, ret):
    assert ret == 1, ret
    assert [n for n in s.names() if n.startswith("GETLN")] == ["GETLN1", "GETLN"]
EOF
t getln_one_and_plain

# --- Window and I/O hooks --------------------------------------------------------

cat >window_set.c <<'EOF'
#include "t.h"
int main() {
    a2_setwnd(5, 30, 2, 22);
    if (peek(32) != 5 || peek(33) != 30 || peek(34) != 2 || peek(35) != 22) return 2;
    if (a2_cursor_row() != 2) return 3;
    return 1;
}
EOF
t window_set

cat >window_reset.c <<'EOF'
#include "t.h"
int main() {
    a2_setwnd(10, 10, 10, 12);
    a2_setwnd(0, 40, 0, 24);
    if (peek(32) != 0 || peek(33) != 40 || peek(34) != 0 || peek(35) != 24) return 2;
    a2_htab(39);
    if (a2_cursor_col() != 39 || a2_cursor_row() != 0) return 3;
    return 1;
}
EOF
t window_reset

cat >monitor_misc_one.c <<'EOF'
#include "t.h"
int main() {
    a2_init();
    a2_scroll();
    a2_inport(3);
    a2_outport(1);
    a2_monitor();
    return 1;
}
EOF
cat >monitor_misc_one.py <<'EOF'
def check(s, ret):
    assert ret == 1
    assert s.names() == ["INIT", "SCROLL", "INPORT", "OUTPORT", "MONZ"], s.names()
    assert s.entries("INPORT")[0][0] == 3 and s.entries("OUTPORT")[0][0] == 1
EOF
t monitor_misc_one

cat >monitor_misc_two.c <<'EOF'
#include "t.h"
int main() {
    a2_outport(6);
    a2_inport(0);
    a2_monitor();
    a2_scroll();
    a2_init();
    return 1;
}
EOF
cat >monitor_misc_two.py <<'EOF'
def check(s, ret):
    assert ret == 1
    assert s.names() == ["OUTPORT", "INPORT", "MONZ", "SCROLL", "INIT"], s.names()
    assert s.entries("INPORT")[0][0] == 0 and s.entries("OUTPORT")[0][0] == 6
EOF
t monitor_misc_two

cat >cassette_one.c <<'EOF'
#include "t.h"
int main() {
    a2_cassette_write(768, 1023);
    a2_cassette_read(8192, 8447);
    return 1;
}
EOF
cat >cassette_one.py <<'EOF'
def check(s, ret):
    assert ret == 1
    assert s.a1_a2_a4("WRITE")[0][:2] == (768, 1023)
    assert s.a1_a2_a4("READ")[0][:2] == (8192, 8447)
EOF
t cassette_one

cat >cassette_two.c <<'EOF'
#include "t.h"
int main() {
    a2_cassette_read(2048, 2049);
    a2_cassette_write(-24576, -1);
    return 1;
}
EOF
cat >cassette_two.py <<'EOF'
def check(s, ret):
    assert ret == 1
    assert s.names() == ["READ", "WRITE"]
    assert s.a1_a2_a4("READ")[0][:2] == (2048, 2049)
    assert s.a1_a2_a4("WRITE")[0][:2] == (0xA000, 0xFFFF)
EOF
t cassette_two

# --- Lo-res NEXTCOL and hi-res additions ------------------------------------------

cat >nextcol_one.c <<'EOF'
#include "t.h"
int main() {
    a2_color(2);
    a2_nextcol();
    return 1;
}
EOF
cat >nextcol_one.py <<'EOF'
def check(s, ret):
    assert s.names() == ["SETCOL", "NEXTCOL"], s.names()
EOF
t nextcol_one

cat >nextcol_three.c <<'EOF'
#include "t.h"
int main() {
    a2_nextcol();
    a2_nextcol();
    a2_plot(1, 2);
    a2_nextcol();
    return 1;
}
EOF
cat >nextcol_three.py <<'EOF'
def check(s, ret):
    assert s.names() == ["NEXTCOL", "NEXTCOL", "PLOT", "NEXTCOL"], s.names()
EOF
t nextcol_three

cat >hires_one.c <<'EOF'
#include "t.h"
int main() {
    a2_hclr();
    a2_hbkgnd();
    a2_hposn(279, 191);
    a2_hscale(3);
    if (peek(231) != 3) return 2;
    a2_draw(24576, 16);
    a2_xdraw(4660, 63);
    return 1;
}
EOF
cat >hires_one.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.names() == ["HCLR", "BKGND", "HPOSN", "DRAW0", "XDRAW0"], s.names()
    assert s.entries("HPOSN")[0] == (191, 0x17, 1)
    assert s.entries("DRAW0")[0] == (16, 0x00, 0x60)
    assert s.entries("XDRAW0")[0] == (63, 0x34, 0x12)
EOF
t hires_one

cat >hires_two.c <<'EOF'
#include "t.h"
int main() {
    a2_hscale(1);
    if (peek(231) != 1) return 2;
    a2_hposn(0, 0);
    a2_xdraw(768, 0);
    a2_draw(-512, 32);
    a2_hbkgnd();
    a2_hclr();
    return 1;
}
EOF
cat >hires_two.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.names() == ["HPOSN", "XDRAW0", "DRAW0", "BKGND", "HCLR"], s.names()
    assert s.entries("HPOSN")[0] == (0, 0, 0)
    assert s.entries("XDRAW0")[0] == (0, 0x00, 0x03)
    assert s.entries("DRAW0")[0] == (32, 0x00, 0xFE)
EOF
t hires_two

# --- Soft switches ----------------------------------------------------------------

cat >kbd_one.c <<'EOF'
#include "t.h"
int main() {
    if (!a2_kbhit()) return 2;
    if (a2_kbd() != 0xC1) return 3;
    a2_kbd_strobe();
    if (a2_kbhit()) return 4;
    return 1;
}
EOF
cat >kbd_one.py <<'EOF'
def setup(s):
    s.keys = [ord("A")]
EOF
t kbd_one

cat >kbd_two.c <<'EOF'
#include "t.h"
int main() {
    if (a2_kbd() != 0xF8) return 2;
    if (a2_kbd() != 0xF8) return 3;
    a2_kbd_strobe();
    if (a2_kbd() != 0xF9) return 4;
    a2_kbd_strobe();
    if (a2_kbhit() || a2_kbd() >= 128) return 5;
    return 1;
}
EOF
cat >kbd_two.py <<'EOF'
def setup(s):
    s.keys = [ord("x"), ord("y")]
EOF
t kbd_two

cat >buttons_one.c <<'EOF'
#include "t.h"
int main() {
    if (!a2_button(0) || a2_button(1) || !a2_button(2) || a2_button(3)) return 2;
    return 1;
}
EOF
cat >buttons_one.py <<'EOF'
def setup(s):
    s.buttons = [1, 0, 1]
EOF
t buttons_one

cat >buttons_two.c <<'EOF'
#include "t.h"
int main() {
    if (a2_button(0) || !a2_button(1) || a2_button(2)) return 2;
    return 1;
}
EOF
cat >buttons_two.py <<'EOF'
def setup(s):
    s.buttons = [0, 1, 0]
EOF
t buttons_two

cat >annunciators_one.c <<'EOF'
#include "t.h"
int main() {
    a2_annunciator(0, 1);
    a2_annunciator(1, 0);
    a2_annunciator(2, 1);
    a2_annunciator(3, 0);
    a2_annunciator(4, 1);
    return 1;
}
EOF
cat >annunciators_one.py <<'EOF'
def check(s, ret):
    assert s.switches == [0xC059, 0xC05A, 0xC05D, 0xC05E], [hex(a) for a in s.switches]
EOF
t annunciators_one

cat >annunciators_two.c <<'EOF'
#include "t.h"
int main() {
    a2_annunciator(3, 1);
    a2_annunciator(2, 0);
    a2_annunciator(1, 1);
    a2_annunciator(0, 0);
    return 1;
}
EOF
cat >annunciators_two.py <<'EOF'
def check(s, ret):
    assert s.switches == [0xC05F, 0xC05C, 0xC05B, 0xC058], [hex(a) for a in s.switches]
EOF
t annunciators_two

cat >display_switches_one.c <<'EOF'
#include "t.h"
int main() {
    a2_sw_graphics();
    a2_sw_fullscreen();
    a2_sw_page2();
    a2_sw_hires();
    return 1;
}
EOF
cat >display_switches_one.py <<'EOF'
def check(s, ret):
    assert s.switches == [0xC050, 0xC052, 0xC055, 0xC057], [hex(a) for a in s.switches]
EOF
t display_switches_one

cat >display_switches_two.c <<'EOF'
#include "t.h"
int main() {
    a2_sw_text();
    a2_sw_mixed();
    a2_sw_page1();
    a2_sw_lores();
    return 1;
}
EOF
cat >display_switches_two.py <<'EOF'
def check(s, ret):
    assert s.switches == [0xC051, 0xC053, 0xC054, 0xC056], [hex(a) for a in s.switches]
EOF
t display_switches_two

# --- ProDOS MLI -----------------------------------------------------------------

cat >pd_path_build.c <<'EOF'
#include "t.h"
unsigned char p[65];
int main() {
    if (pd_path(&p[0], "/TEST/A") != a2_addr(&p[0])) return 2;
    if (p[0] != 7 || p[1] != '/' || p[7] != 'A') return 3;
    pd_path(&p[0], "");
    if (p[0] != 0) return 4;
    return 1;
}
EOF
t pd_path_build apple2_prodos

cat >pd_path_truncates.c <<'EOF'
#include "t.h"
unsigned char p[65];
int main() {
    pd_path(&p[0], "/TEST/0123456789012345678901234567890123456789012345678901234567890123456789");
    if (p[0] != 64) return 2;
    if (p[64] != '7') return 3;
    return 1;
}
EOF
t pd_path_truncates apple2_prodos

cat >pd_file_roundtrip.c <<'EOF'
#include "t.h"
unsigned char path[20];
unsigned char out[12] = {72, 69, 76, 76, 79, 32, 87, 79, 82, 76, 68, 0};  // "HELLO WORLD"
unsigned char in[12];
int main() {
    unsigned char ref;
    pd_path(&path[0], "DATA");
    if (pd_create(a2_addr(&path[0]), 195, 6, 8192, 1) != 0) return 2;
    if (pd_open(a2_addr(&path[0]), 16384) != 0) return 3;
    ref = pd_open_refnum();
    if (pd_write(ref, a2_addr(&out[0]), 11) != 0 || pd_write_transcount() != 11) return 4;
    if (pd_get_mark(ref) != 0 || pd_mark() != 11) return 5;
    if (pd_get_eof(ref) != 0 || pd_eof() != 11) return 6;
    if (pd_set_mark(ref, 6) != 0) return 7;
    if (pd_read(ref, a2_addr(&in[0]), 5) != 0 || pd_read_transcount() != 5) return 8;
    if (in[0] != 'W' || in[4] != 'D') return 9;
    if (pd_set_eof(ref, 5) != 0) return 10;
    if (pd_get_eof(ref) != 0 || pd_eof() != 5) return 11;
    if (pd_flush(ref) != 0) return 12;
    if (pd_close(ref) != 0) return 13;
    if (pd_flush(ref) != 67) return 14;
    return 1;
}
EOF
cat >pd_file_roundtrip.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.prodos.files["/TEST/DATA"]["data"]) == b"HELLO"
EOF
t pd_file_roundtrip apple2_prodos

cat >pd_newline_mark.c <<'EOF'
#include "t.h"
unsigned char path[20];
unsigned char in[100];
int main() {
    unsigned char ref;
    pd_path(&path[0], "/TEST/LINES");
    if (pd_open(a2_addr(&path[0]), 24576) != 0) return 2;
    ref = pd_open_refnum();
    if (pd_newline(ref, 127, 13) != 0) return 3;
    if (pd_read(ref, a2_addr(&in[0]), 100) != 0 || pd_read_transcount() != 3) return 4;
    if (pd_get_mark(ref) != 0 || pd_mark() != 3) return 5;
    if (pd_read(ref, a2_addr(&in[0]), 100) != 0 || pd_read_transcount() != 3 || in[0] != 'C') return 6;
    if (pd_read(ref, a2_addr(&in[0]), 100) != 76) return 7;
    if (pd_set_mark(ref, 70000L) != 77) return 8;
    if (pd_newline(ref, 0, 0) != 0) return 9;
    if (pd_set_mark(ref, 0) != 0) return 10;
    if (pd_read(ref, a2_addr(&in[0]), 100) != 0 || pd_read_transcount() != 6) return 11;
    if (pd_close(0) != 0) return 12;
    return 1;
}
EOF
cat >pd_newline_mark.py <<'EOF'
def setup(s):
    s.prodos.files["/TEST/LINES"] = {"access": 0xC3, "type": 4, "aux": 0, "storage": 1,
        "data": bytearray(b"AB\rCD\r"), "mdate": 0, "mtime": 0, "cdate": 0, "ctime": 0}
def check(s, ret):
    assert ret == 1, ret
    assert s.prodos.refs == {}
EOF
t pd_newline_mark apple2_prodos

cat >pd_rename_info.c <<'EOF'
#include "t.h"
unsigned char oldp[20];
unsigned char newp[20];
int main() {
    pd_path(&oldp[0], "OLD");
    pd_path(&newp[0], "NEW");
    if (pd_create(a2_addr(&oldp[0]), 227, 4, 0, 1) != 0) return 2;
    if (pd_rename(a2_addr(&oldp[0]), a2_addr(&newp[0])) != 0) return 3;
    if (pd_get_file_info(a2_addr(&oldp[0])) != 70) return 4;
    if (pd_set_file_info(a2_addr(&newp[0]), 195, 6, 8192, 15461, 2350) != 0) return 5;
    if (pd_get_file_info(a2_addr(&newp[0])) != 0) return 6;
    if (pd_info_access() != 195 || pd_info_file_type() != 6 || pd_info_aux_type() != 8192) return 7;
    if (pd_info_mod_date() != 15461 || pd_info_mod_time() != 2350) return 8;
    if (pd_destroy(a2_addr(&newp[0])) != 0) return 9;
    if (pd_destroy(a2_addr(&newp[0])) != 70) return 10;
    return 1;
}
EOF
cat >pd_rename_info.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.prodos.files == {}
EOF
t pd_rename_info apple2_prodos

cat >pd_info_dates.c <<'EOF'
#include "t.h"
unsigned char p[20];
unsigned char other[20];
int main() {
    pd_path(&p[0], "/TEST/OLDFILE");
    if (pd_get_file_info(a2_addr(&p[0])) != 0) return 2;
    if (pd_info_create_date() != 8737 || pd_info_create_time() != 3082) return 3;
    if (pd_info_mod_date() != 8738 || pd_info_blocks_used() != 3) return 4;
    if (pd_set_file_info(a2_addr(&p[0]), 1, 4, 0, 0, 0) != 0) return 5;
    if (pd_get_file_info(a2_addr(&p[0])) != 0 || pd_info_mod_date() != 12345) return 6;
    if (pd_open(a2_addr(&p[0]), 16384) != 0) return 7;
    if (pd_destroy(a2_addr(&p[0])) != 80) return 8;
    pd_path(&other[0], "/OTHER/OLDFILE");
    if (pd_rename(a2_addr(&p[0]), a2_addr(&other[0])) != 64) return 9;
    if (pd_info_create_date() != 8737) return 10;
    return 1;
}
EOF
cat >pd_info_dates.py <<'EOF'
def setup(s):
    s.prodos.clock = (12345, 1000)
    s.prodos.files["/TEST/OLDFILE"] = {"access": 0xC3, "type": 4, "aux": 0, "storage": 2,
        "data": bytearray(600), "mdate": 8738, "mtime": 0, "cdate": 8737, "ctime": 3082}
EOF
t pd_info_dates apple2_prodos

cat >pd_prefix_online.c <<'EOF'
#include "t.h"
unsigned char buf[65];
unsigned char dir[20];
unsigned char vol[16];
int main() {
    if (pd_get_prefix(a2_addr(&buf[0])) != 0) return 2;
    if (buf[0] != 6 || buf[1] != '/' || buf[6] != '/') return 3;
    pd_path(&dir[0], "SUB");
    if (pd_create(a2_addr(&dir[0]), 195, 15, 0, 13) != 0) return 4;
    pd_path(&dir[0], "/TEST/SUB");
    if (pd_set_prefix(a2_addr(&dir[0])) != 0) return 5;
    if (pd_get_prefix(a2_addr(&buf[0])) != 0 || buf[0] != 10 || buf[8] != 'U') return 6;
    if (pd_on_line(96, a2_addr(&vol[0])) != 0) return 7;
    if (vol[0] != 100 || vol[1] != 'T' || vol[4] != 'T') return 8;
    return 1;
}
EOF
t pd_prefix_online apple2_prodos

cat >pd_online_all.c <<'EOF'
#include "t.h"
unsigned char all[256];
unsigned char bad[20];
int main() {
    if (pd_on_line(0, a2_addr(&all[0])) != 0) return 2;
    if (all[0] != 100 || all[16] != 0) return 3;
    if (pd_on_line(16, a2_addr(&all[0])) != 40) return 4;
    pd_path(&bad[0], "NOPE");
    if (pd_set_prefix(a2_addr(&bad[0])) != 70) return 5;
    return 1;
}
EOF
t pd_online_all apple2_prodos

cat >pd_buffers.c <<'EOF'
#include "t.h"
unsigned char p[20];
int main() {
    unsigned char ref;
    pd_path(&p[0], "F");
    pd_create(a2_addr(&p[0]), 195, 6, 0, 1);
    if (pd_open(a2_addr(&p[0]), 16384) != 0) return 2;
    ref = pd_open_refnum();
    if (pd_get_buf(ref) != 0 || pd_buf() != 16384) return 3;
    if (pd_set_buf(ref, 17408) != 0) return 4;
    if (pd_get_buf(ref) != 0 || pd_buf() != 17408) return 5;
    if (pd_set_buf(ref, 17409) != 86) return 6;
    return 1;
}
EOF
t pd_buffers apple2_prodos

cat >pd_bad_refs.c <<'EOF'
#include "t.h"
unsigned char p[20];
int main() {
    unsigned char ref;
    if (pd_get_buf(9) != 67) return 2;
    if (pd_set_buf(9, 16384) != 67) return 3;
    if (pd_get_eof(9) != 67 || pd_set_eof(9, 1) != 67) return 4;
    if (pd_get_mark(9) != 67 || pd_newline(9, 127, 13) != 67) return 5;
    pd_path(&p[0], "G");
    pd_create(a2_addr(&p[0]), 195, 6, 0, 1);
    pd_open(a2_addr(&p[0]), 8192);
    ref = pd_open_refnum();
    if (pd_set_eof(ref, 300000L) != 0) return 6;
    if (pd_get_eof(ref) != 0 || pd_eof() != 300000L) return 7;
    if (pd_set_mark(ref, 300001L) != 77) return 8;
    if (pd_set_mark(ref, 299999L) != 0 || pd_get_mark(ref) != 0 || pd_mark() != 299999L) return 9;
    return 1;
}
EOF
t pd_bad_refs apple2_prodos

cat >pd_blocks_one.c <<'EOF'
#include "t.h"
unsigned char blk[512];
int main() {
    if (pd_read_block(96, a2_addr(&blk[0]), 5) != 0) return 2;
    if (blk[0] != 5 || blk[10] != 15) return 3;
    blk[0] = 99;
    if (pd_write_block(96, a2_addr(&blk[0]), 9) != 0) return 4;
    if (pd_read_block(16, a2_addr(&blk[0]), 0) != 40) return 5;
    return 1;
}
EOF
cat >pd_blocks_one.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.prodos.blocks[9][0] == 99 and s.prodos.blocks[9][10] == 15
EOF
t pd_blocks_one apple2_prodos

cat >pd_blocks_two.c <<'EOF'
#include "t.h"
unsigned char blk[512];
int main() {
    int i;
    for (i = 0; i < 512; i = i + 1) blk[i] = 7;
    if (pd_write_block(96, a2_addr(&blk[0]), 3) != 0) return 2;
    blk[100] = 0;
    if (pd_read_block(96, a2_addr(&blk[0]), 3) != 0 || blk[100] != 7) return 3;
    if (pd_write_block(96, a2_addr(&blk[0]), 280) != 45) return 4;
    return 1;
}
EOF
t pd_blocks_two apple2_prodos

cat >pd_globals_one.c <<'EOF'
#include "t.h"
int main() {
    if (pd_get_time() != 0) return 2;
    if (pd_date() != 15461 || pd_time() != 2350) return 3;
    if (pd_machid() != 179 || pd_devnum() != 96 || pd_kversion() != 35) return 4;
    pd_set_level(2);
    if (pd_level() != 2) return 5;
    return 1;
}
EOF
cat >pd_globals_one.py <<'EOF'
def setup(s):
    s.prodos.clock = (15461, 2350)
EOF
t pd_globals_one apple2_prodos

cat >pd_globals_two.c <<'EOF'
#include "t.h"
unsigned char a[4];
unsigned char b[4];
int main() {
    if (pd_level() != 0 || pd_date() != 0) return 2;
    pd_get_time();
    if (pd_date() != -1 || pd_time() != 4123) return 3;
    pd_path(&a[0], "A");
    pd_path(&b[0], "B");
    pd_create(a2_addr(&a[0]), 195, 6, 0, 1);
    pd_create(a2_addr(&b[0]), 195, 6, 0, 1);
    pd_open(a2_addr(&a[0]), 8192);
    pd_set_level(5);
    if (peek(49044) != 5) return 4;
    pd_open(a2_addr(&b[0]), 12288);
    if (pd_close(0) != 0) return 5;
    return 1;
}
EOF
cat >pd_globals_two.py <<'EOF'
def setup(s):
    s.prodos.clock = (0xFFFF, 4123)
def check(s, ret):
    assert ret == 1, ret
    assert [r["path"] for r in s.prodos.refs.values()] == ["/TEST/A"]
EOF
t pd_globals_two apple2_prodos

cat >pd_interrupts_one.c <<'EOF'
#include "t.h"
int main() {
    if (pd_alloc_interrupt(768) != 0 || pd_int_num() != 1) return 2;
    if (pd_alloc_interrupt(784) != 0 || pd_int_num() != 2) return 3;
    if (pd_dealloc_interrupt(1) != 0) return 4;
    if (pd_dealloc_interrupt(1) != 83) return 5;
    return 1;
}
EOF
cat >pd_interrupts_one.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.prodos.handlers == {2: 784}
EOF
t pd_interrupts_one apple2_prodos

cat >pd_interrupts_two.c <<'EOF'
#include "t.h"
int main() {
    int i;
    if (pd_alloc_interrupt(0) != 83) return 2;
    for (i = 0; i < 4; i = i + 1) {
        if (pd_alloc_interrupt(768 + i) != 0) return 3;
    }
    if (pd_alloc_interrupt(800) != 37) return 4;
    if (pd_dealloc_interrupt(3) != 0) return 5;
    if (pd_alloc_interrupt(801) != 0 || pd_int_num() != 3) return 6;
    return 1;
}
EOF
t pd_interrupts_two apple2_prodos

cat >pd_quit_ends.c <<'EOF'
#include "t.h"
int main() {
    pd_quit();
    return 2;
}
EOF
cat >pd_quit_ends.py <<'EOF'
def check(s, ret):
    assert s.quit and ret is None, ret
    cmd, plist = s.prodos.calls[-1]
    assert cmd == 0x65
    assert [s.mem[plist + i] for i in range(7)] == [4, 0, 0, 0, 0, 0, 0]
EOF
t pd_quit_ends apple2_prodos

cat >pd_quit_error.c <<'EOF'
#include "t.h"
int main() {
    return pd_quit() + 100;
}
EOF
cat >pd_quit_error.py <<'EOF'
def setup(s):
    s.prodos.reject_quit = 0x27
def check(s, ret):
    assert ret == 0x27 + 100, ret
    assert not s.quit
EOF
t pd_quit_error apple2_prodos

# --- BASIC INPUT/PRINT runtime -------------------------------------------------

cat >basic.h <<'EOF'
#include "t.h"
#include "basic_apple2.h"
EOF

cat >basic_input_int_one.c <<'EOF'
#include "basic.h"
int main() {
    if (__basic_input_int() != -123) return 2;
    if (__basic_input_int() != 45) return 3;
    return 1;
}
EOF
cat >basic_input_int_one.py <<'EOF'
def setup(s):
    s.lines = ["  -123", "45ABC"]
EOF
t basic_input_int_one basic_apple2

cat >basic_input_int_two.c <<'EOF'
#include "basic.h"
int main() {
    if (__basic_input_int() != 7) return 2;
    if (__basic_input_int() != 0) return 3;
    if (__basic_input_int() != 32767) return 4;
    return 1;
}
EOF
cat >basic_input_int_two.py <<'EOF'
def setup(s):
    s.lines = ["+7", "", "32767"]
def check(s, ret):
    assert ret == 1, ret
    assert s.names().count("GETLN1") == 3
EOF
t basic_input_int_two basic_apple2

cat >basic_input_str_one.c <<'EOF'
#include "basic.h"
int main() {
    char *a;
    char *b;
    a = __basic_input_str();
    b = __basic_input_str();
    if (a[0] != 'H' || a[1] != 'I' || a[2] != 0) return 2;
    if (b[0] != 'Y' || b[2] != 'U' || b[3] != 0) return 3;
    return 1;
}
EOF
cat >basic_input_str_one.py <<'EOF'
def setup(s):
    s.lines = ["HI", "YOU"]
EOF
t basic_input_str_one basic_apple2

cat >basic_input_str_two.c <<'EOF'
#include "basic.h"
int main() {
    char *a;
    char *e;
    int i;
    a = __basic_input_str();
    for (i = 0; a[i] != 0; i = i + 1) {}
    if (i != 63) return 2;
    __basic_input_str();
    __basic_input_str();
    __basic_input_str();
    e = __basic_input_str();
    if (e != a || e[0] != 'Q') return 3;
    return 1;
}
EOF
cat >basic_input_str_two.py <<'EOF'
def setup(s):
    s.lines = ["X" * 70, "B", "C", "D", "Q"]
EOF
t basic_input_str_two basic_apple2

cat >basic_print_tab_one.c <<'EOF'
#include "basic.h"
int main() {
    __basic_print_str("AB");
    __basic_print_tab();
    if (a2_cursor_col() != 16) return 2;
    __basic_print_tab();
    if (a2_cursor_col() != 32) return 3;
    __basic_print_tab();
    if (a2_cursor_col() != 0) return 4;
    return 1;
}
EOF
cat >basic_print_tab_one.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.text() == "AB\n", repr(s.text())
EOF
t basic_print_tab_one basic_apple2

cat >basic_print_tab_two.c <<'EOF'
#include "basic.h"
int main() {
    a2_htab(23);
    __basic_print_tab();
    if (a2_cursor_col() != 32) return 2;
    a2_htab(24);
    __basic_print_tab();
    if (a2_cursor_col() != 0) return 3;
    __basic_print_tab();
    if (a2_cursor_col() != 16) return 4;
    return 1;
}
EOF
cat >basic_print_tab_two.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.text() == "\n", repr(s.text())
EOF
t basic_print_tab_two basic_apple2

cat >basic_program_input.bas <<'EOF'
10 INPUT "N", N
20 INPUT M
30 PRINT N * 2, M
40 END
EOF
cat >basic_program_input.py <<'EOF'
def setup(s):
    s.lines = ["21", "5"]
def check(s, ret):
    assert s.text() == "N21\n5\n425\n", repr(s.text())
    assert s.names().count("GETLN1") == 2
EOF
t basic_program_input basic_apple2

cat >basic_program_input_two.bas <<'EOF'
10 INPUT X
20 INPUT Y
30 PRINT X + Y
40 END
EOF
cat >basic_program_input_two.py <<'EOF'
def setup(s):
    s.lines = ["-5", "12"]
def check(s, ret):
    assert s.text() == "-5\n12\n7\n", repr(s.text())
EOF
t basic_program_input_two basic_apple2

# --- Pascal read/readln runtime ------------------------------------------------

cat >pascal.h <<'EOF'
#include "t.h"
#include "pascal_apple2.h"
EOF

cat >pascal_read_int_one.c <<'EOF'
#include "pascal.h"
int main() {
    if (__pascal_read_int() != 12) return 2;
    if (__pascal_read_int() != -34) return 3;
    if (__pascal_read_int() != 56) return 4;
    return 1;
}
EOF
cat >pascal_read_int_one.py <<'EOF'
def setup(s):
    s.lines = ["12 -34", "  56"]
def check(s, ret):
    assert ret == 1, ret
    assert s.names().count("GETLN1") == 2
EOF
t pascal_read_int_one pascal_apple2

cat >pascal_read_int_two.c <<'EOF'
#include "pascal.h"
int main() {
    if (__pascal_read_int() != 9) return 2;
    if (__pascal_read_char() != 'X') return 3;
    if (__pascal_read_int() != 100) return 4;
    return 1;
}
EOF
cat >pascal_read_int_two.py <<'EOF'
def setup(s):
    s.lines = ["", "+9X", "", "100"]
EOF
t pascal_read_int_two pascal_apple2

cat >pascal_read_char_one.c <<'EOF'
#include "pascal.h"
int main() {
    if (__pascal_read_char() != 'A') return 2;
    if (__pascal_read_char() != 'B') return 3;
    if (__pascal_read_char() != ' ') return 4;
    if (__pascal_read_char() != 'C') return 5;
    return 1;
}
EOF
cat >pascal_read_char_one.py <<'EOF'
def setup(s):
    s.lines = ["AB", "C"]
EOF
t pascal_read_char_one pascal_apple2

cat >pascal_read_char_two.c <<'EOF'
#include "pascal.h"
int main() {
    if (__pascal_read_char() != ' ') return 2;
    if (__pascal_read_char() != 'z') return 3;
    if (__pascal_read_char() != ' ') return 4;
    return 1;
}
EOF
cat >pascal_read_char_two.py <<'EOF'
def setup(s):
    s.lines = ["", "z"]
EOF
t pascal_read_char_two pascal_apple2

cat >pascal_program_read.pas <<'EOF'
program sum;
var a, b: integer;
begin
  read(a);
  read(b);
  writeln(a + b)
end.
EOF
cat >pascal_program_read.py <<'EOF'
def setup(s):
    s.lines = ["30 12"]
def check(s, ret):
    assert s.text() == "30 12\n42\n", repr(s.text())
EOF
t pascal_program_read pascal_apple2

cat >pascal_program_readln.pas <<'EOF'
program echo;
var c: char;
    n: integer;
begin
  readln(n);
  read(c);
  write(c);
  writeln(n * 3)
end.
EOF
cat >pascal_program_readln.py <<'EOF'
def setup(s):
    s.lines = ["-4", "Q"]
def check(s, ret):
    assert s.text() == "-4\n -12\n", repr(s.text())
EOF
t pascal_program_readln pascal_apple2

echo "$pass passed"
exit $fail
