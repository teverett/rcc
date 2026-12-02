#!/usr/bin/env bash
# Tests src/rt/vic20/ (vic20.c, vic20_con.c, vic20_kernal.c, vic20_sys.c, vic20_file.c,
# vic20_iec.c, vic20_vic.c, vic20_io.c) on py65's 6502 core through tests/vic20_sim.py, a model of
# the VIC-20 KERNAL calls, the VIC chip and the two VIAs written from the VIC-20 Programmer's
# Reference Guide and the commented VIC-20 ROM disassembly.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the Vic20Sim before
# the program starts, and an optional check(s, ret) run after it halts (by default ret must be
# 1). A snippet that sets EXPECT_ERROR expects the run to fail with a message containing it. A
# snippet that sets VECTORED/IRQ runs with the real jump table and RAM vectors and a periodic
# interrupt. Programs run on a machine with 24K of expansion RAM, linked at $1201, unless the
# snippet sets UNEXPANDED = True: then they are linked at $1001 and must fit below the screen at
# $1E00, with no RAM at $0400-$0FFF.
#
# Usage: tests/run_vic20_rt_tests.sh [path/to/rcc]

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

export PYTHONDONTWRITEBYTECODE=1
VIC20_DIR="$ROOT_DIR/src/rt/vic20"
LIBS="vic20 vic20_con vic20_kernal vic20_sys vic20_file vic20_iec vic20_vic vic20_io"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$VIC20_DIR"/*.h "$VIC20_DIR"/*.c .

fail=0
pass=0

ok() {
    echo "PASS $1"
    pass=$((pass + 1))
}

bad() {
    echo "FAIL $1"
    [ -n "${2:-}" ] && sed 's/^/    /' "$2"
    fail=1
}

# Library builds must be warning-free, on both 6502 targets.
for target in 6502 65c02; do
    for lib in $LIBS; do
        if "$RCC" --target="$target" --format=coff --out="${lib}_$target.o" "$lib.c" >"$lib.log" 2>&1 \
            && [ ! -s "$lib.log" ]; then
            ok "${lib}_builds_without_warnings_$target"
        else
            bad "${lib}_builds_without_warnings_$target" "$lib.log"
        fi
    done
done

cat >drive.py <<'PY'
import sys
sys.path.insert(0, sys.argv[3])
from vic20_sim import Vic20Sim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = Vic20Sim(sys.argv[1], vectored=ns.get("VECTORED", False), irq=ns.get("IRQ", 0),
             unexpanded=ns.get("UNEXPANDED", False))
if "setup" in ns:
    ns["setup"](s)
if "EXPECT_ERROR" in ns:
    try:
        s.run()
    except RuntimeError as e:
        assert ns["EXPECT_ERROR"] in str(e), str(e)
        print("expected failure:", e)
        sys.exit(0)
    raise SystemExit("run did not fail with %r" % ns["EXPECT_ERROR"])
ret = s.run()
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME [lib...]: builds NAME.c, links it with vic20.o and the named vic20_<lib>.o objects (at
# $1001 if NAME.py sets UNEXPANDED = True, else $1201), and runs NAME.py's snippet.
t() {
    local name="$1"
    shift
    local objs=(vic20_6502.o)
    for lib in "$@"; do objs+=("vic20_${lib}_6502.o"); done
    [ -f "$name.py" ] || : >"$name.py"
    local base='$1201'
    if grep -q '^UNEXPANDED = True' "$name.py"; then base='$1001'; fi
    if "$RCC" --target=6502 --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=6502 --format=raw --base="$base" --out="$name.flat" \
            "$name.o" "${objs[@]}" >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        ok "$name"
    else
        bad "$name" "$name.log"
    fi
}

cat >t.h <<'EOF'
#include "vic20.h"
char line[30];
unsigned char buf[40];
int same(char *a, char *b) {
    int i;
    i = 0;
    while (a[i] != 0 || b[i] != 0) {
        if (a[i] != b[i]) return 0;
        i = i + 1;
    }
    return 1;
}
EOF

# --- vic20.lib: console output and keyboard, on an unexpanded machine ---

cat >hello_unexpanded_vectored.c <<'EOF'
#include "vic20.h"
int main() {
    v20_clrscr();
    v20_puts("HELLO, WORLD!");
    v20_crout();
    return 1;
}
EOF
cat >hello_unexpanded_vectored.py <<'EOF'
UNEXPANDED = True
VECTORED = True
IRQ = 150
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.out) == b"\x93HELLO, WORLD!\r", s.out
    assert s.irqs > 0 and s.lost_writes == [], s.lost_writes
EOF
t hello_unexpanded_vectored

cat >vectored_detects_clobbered_vector.c <<'EOF'
#include "vic20.h"
int main() {
    *(unsigned char *)0x0326u = 0;
    v20_chrout(65);
    return 1;
}
EOF
cat >vectored_detects_clobbered_vector.py <<'EOF'
UNEXPANDED = True
VECTORED = True
EXPECT_ERROR = "IBSOUT at $0326 was overwritten"
EOF
t vectored_detects_clobbered_vector

cat >getin_and_getch.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_getin() != 0) return 2;
    if (v20_getch() != 65) return 3;
    if (v20_getch() != 66) return 4;
    return 1;
}
EOF
cat >getin_and_getch.py <<'EOF'
UNEXPANDED = True
VECTORED = True
IRQ = 300
def setup(s):
    s.typed = [65, 66]
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0xC6] == 0
EOF
t getin_and_getch

cat >checkstop_down_and_up.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_checkstop()) return 2;
    *(unsigned char *)0x91u = 0xFE;
    if (!v20_checkstop()) return 3;
    if (v20_getin() != 0) return 4;
    return 1;
}
EOF
cat >checkstop_down_and_up.py <<'EOF'
UNEXPANDED = True
def setup(s):
    s.mem[0x91] = 0xFF
    s.mem[0x277], s.mem[0xC6] = 65, 1
EOF
t checkstop_down_and_up

# --- vic20_kernal.lib: any entry point ---

cat >kernal_returns_x_y_carry.c <<'EOF'
#include "vic20.h"
int main() {
    v20_kernal(V20_IOBASE, 0, 0, 0, 0);
    if (v20_kernal_x() != 0x10 || v20_kernal_y() != 0x91) return 2;
    v20_kernal(V20_CHKIN, 0, 9, 0, 0);
    if (!v20_kernal_carry()) return 3;
    if (v20_kernal(V20_CHKIN, 0, 9, 0, 0) != V20_ERR_FILE_NOT_OPEN) return 4;
    v20_kernal(V20_CLRCHN, 0, 0, 0, 0);
    if (v20_kernal_carry()) return 5;
    v20_kernal(V20_PLOT, 0, 7, 12, 0);
    v20_kernal(V20_PLOT, 0, 0, 0, 1);
    if (v20_kernal_x() != 7 || v20_kernal_y() != 12) return 6;
    return 1;
}
EOF
t kernal_returns_x_y_carry kernal

cat >kernal_vectored_clock.c <<'EOF'
#include "vic20.h"
int main() {
    v20_kernal(V20_SETTIM, 0x56, 0x34, 0x12, 0);
    if (v20_kernal(V20_RDTIM, 0, 0, 0, 0) != 0x56) return 2;
    if (v20_kernal_x() != 0x34 || v20_kernal_y() != 0x12) return 3;
    v20_kernal(V20_CHROUT, 65, 0, 0, 0);
    return 1;
}
EOF
cat >kernal_vectored_clock.py <<'EOF'
VECTORED = True
def check(s, ret):
    assert ret == 1, ret
    assert (s.mem[0xA0], s.mem[0xA1], s.mem[0xA2]) == (0x12, 0x34, 0x56)
    assert s.out == [65], s.out
EOF
t kernal_vectored_clock kernal

cat >kernal_no_cint_entry.c <<'EOF'
#include "vic20.h"
int main() {
    v20_kernal(0xFF81u, 0, 0, 0, 0);
    return 1;
}
EOF
cat >kernal_no_cint_entry.py <<'EOF'
EXPECT_ERROR = "unmodeled ROM address $FF81"
EOF
t kernal_no_cint_entry kernal

# --- vic20_con.lib: colors, reverse, line input, cursor ---

cat >console_colors_reverse_home.c <<'EOF'
#include "vic20.h"
int main() {
    v20_textcolor(V20_RED);
    v20_reverse(1);
    v20_puts("HI");
    v20_reverse(0);
    v20_textcolor(V20_YELLOW);
    v20_textcolor(V20_BLACK);
    v20_home();
    return 1;
}
EOF
cat >console_colors_reverse_home.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.out == [28, 18, 72, 73, 146, 158, 144, 19], s.out
EOF
t console_colors_reverse_home con

cat >chrin_readline.c <<'EOF'
#include "t.h"
int main() {
    if (v20_readline(&line[0], 20) != 5) return 2;
    if (!same(&line[0], "HELLO")) return 3;
    if (v20_readline(&line[0], 3) != 3) return 4;
    if (!same(&line[0], "ABC")) return 5;
    if (v20_chrin() != 88) return 6;
    if (v20_chrin() != 13) return 7;
    return 1;
}
EOF
cat >chrin_readline.py <<'EOF'
def setup(s):
    s.lines = ["HELLO", "ABCDEF", "X"]
EOF
t chrin_readline con

cat >cursor_plot_and_screen.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_screen_cols() != 22 || v20_screen_rows() != 23) return 2;
    v20_gotoxy(5, 10);
    if (v20_wherex() != 5 || v20_wherey() != 10) return 3;
    v20_puts("AB");
    if (v20_wherex() != 7 || v20_wherey() != 10) return 4;
    v20_gotoxy(21, 3);
    v20_puts("X");
    if (v20_wherex() != 0 || v20_wherey() != 4) return 5;
    if (v20_readst() != 0) return 6;
    return 1;
}
EOF
cat >cursor_plot_and_screen.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.calls.count("PLOT") == 8 and s.calls.count("SCREEN") == 2, s.calls
    assert (s.mem[0xD6], s.mem[0xD3]) == (4, 0)
EOF
t cursor_plot_and_screen con

# --- vic20_sys.lib: clock, memory bounds, messages, vectors ---

cat >jiffy_clock_set_read.c <<'EOF'
#include "vic20.h"
int main() {
    v20_settim(0x123456);
    if (v20_rdtim() != 0x123456) return 2;
    v20_udtim();
    if (v20_rdtim() != 0x123457) return 3;
    v20_settim(0x00FFFF);
    v20_udtim();
    if (v20_rdtim() != 0x010000) return 4;
    v20_settim(0);
    if (v20_rdtim() != 0) return 5;
    return 1;
}
EOF
cat >jiffy_clock_set_read.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert (s.mem[0xA0], s.mem[0xA1], s.mem[0xA2]) == (0, 0, 0)
    assert "SETTIM" in s.calls and "UDTIM" in s.calls
EOF
t jiffy_clock_set_read sys

cat >jiffy_clock_ticks.c <<'EOF'
#include "vic20.h"
int main() {
    unsigned long t0;
    v20_settim(0x00FFFE);
    t0 = v20_rdtim();
    while (v20_rdtim() < t0 + 3) {
    }
    if (v20_rdtim() < 0x010001) return 2;
    return 1;
}
EOF
cat >jiffy_clock_ticks.py <<'EOF'
VECTORED = True
IRQ = 400
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0xA0] == 1 and s.mem[0xA1] == 0, (s.mem[0xA0], s.mem[0xA1], s.mem[0xA2])
EOF
t jiffy_clock_ticks sys

cat >memory_bounds_unexpanded.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_memtop() != 0x1E00u) return 2;
    if (v20_membot() != 0x1000u) return 3;
    v20_set_memtop(0x1C00u);
    v20_set_membot(0x1100u);
    if (v20_memtop() != 0x1C00u) return 4;
    if (v20_membot() != 0x1100u) return 5;
    if (v20_iobase() != 0x9110u) return 6;
    return 1;
}
EOF
cat >memory_bounds_unexpanded.py <<'EOF'
UNEXPANDED = True
def check(s, ret):
    assert ret == 1, ret
    assert s.word(0x0283) == 0x1C00 and s.word(0x0281) == 0x1100
EOF
t memory_bounds_unexpanded sys

cat >memory_bounds_expanded.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_memtop() != 0x8000u) return 2;
    if (v20_membot() != 0x1200u) return 3;
    return 1;
}
EOF
t memory_bounds_expanded sys

cat >vectors_read_write_restore.c <<'EOF'
#include "t.h"
int main() {
    v20_vector_read(&buf[0]);
    if (buf[0] != 0xBF || buf[1] != 0xEA) return 2;
    if (buf[18] != 0x7A || buf[19] != 0xF2) return 3;
    if (buf[28] != 0x49 || buf[29] != 0xF5) return 4;
    buf[0] = 0x00;
    buf[1] = 0xC0;
    v20_vector_write(&buf[0]);
    if (*(unsigned char *)0x0315u != 0xC0) return 5;
    v20_restor();
    if (*(unsigned char *)0x0315u != 0xEA) return 6;
    return 1;
}
EOF
t vectors_read_write_restore sys

cat >messages_and_scnkey.c <<'EOF'
#include "vic20.h"
int main() {
    v20_setmsg(0xC0);
    v20_settmo(0x80);
    v20_scnkey();
    if (v20_getin() != 90) return 2;
    return 1;
}
EOF
cat >messages_and_scnkey.py <<'EOF'
UNEXPANDED = True
def setup(s):
    s.typed = [90]
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x9D] == 0xC0 and s.mem[0x0285] == 0x80
    assert s.calls == ["SETMSG", "SETTMO", "SCNKEY", "GETIN"], s.calls
EOF
t messages_and_scnkey sys

# --- vic20_file.lib: logical files ---

cat >file_write_then_read.c <<'EOF'
#include "t.h"
int main() {
    if (v20_open(2, 8, 2, "DATA,S,W") != 0) return 2;
    if (v20_chkout(2) != 0) return 3;
    v20_puts("ONE");
    v20_crout();
    v20_puts("TWO");
    v20_clrchn();
    v20_puts("!");
    v20_close(2);
    if (v20_open(3, 8, 2, "DATA,S,R") != 0) return 4;
    if (v20_chkin(3) != 0) return 5;
    if (v20_readline(&line[0], 20) != 3 || !same(&line[0], "ONE")) return 6;
    if (v20_readst() != 0) return 7;
    if (v20_readline(&line[0], 20) != 3 || !same(&line[0], "TWO")) return 8;
    if ((v20_readst() & V20_ST_EOF) == 0) return 9;
    v20_clrchn();
    v20_close(3);
    return 1;
}
EOF
cat >file_write_then_read.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.disk["DATA"]) == b"ONE\rTWO", s.disk
    assert s.out == [33], s.out
    assert s.mem[0x98] == 0
EOF
t file_write_then_read file con

cat >file_tables_in_kernal_memory.c <<'EOF'
#include "vic20.h"
int main() {
    v20_setlfs(5, 8, 3);
    v20_setnam("LOG,S,W");
    if (v20_open_file() != 0) return 2;
    if (v20_open(4, 3, 0, "") != 0) return 3;
    if (*(unsigned char *)0x98u != 2) return 4;
    if (*(unsigned char *)0x0259u != 5 || *(unsigned char *)0x0263u != 8) return 5;
    if (*(unsigned char *)0x026Du != 0x63) return 6;
    if (*(unsigned char *)0x025Au != 4 || *(unsigned char *)0x0264u != 3) return 7;
    v20_clall();
    if (*(unsigned char *)0x98u != 0) return 8;
    if (v20_chkout(5) != V20_ERR_FILE_NOT_OPEN) return 9;
    return 1;
}
EOF
t file_tables_in_kernal_memory file

cat >file_open_errors.c <<'EOF'
#include "vic20.h"
int main() {
    unsigned char i;
    if (v20_chkin(9) != V20_ERR_FILE_NOT_OPEN) return 2;
    if (v20_open(1, 8, 2, "A,S,W") != 0) return 3;
    if (v20_open(1, 8, 2, "B,S,W") != V20_ERR_FILE_OPEN) return 4;
    if (v20_chkin(1) != V20_ERR_NOT_INPUT_FILE) return 5;
    if (v20_open(2, 9, 2, "C") != V20_ERR_DEVICE_NOT_PRESENT) return 6;
    if (v20_open(3, 0, 0, "") != 0) return 7;
    if (v20_chkout(3) != V20_ERR_NOT_OUTPUT_FILE) return 8;
    i = 10;
    while (i < 18) {
        if (v20_open(i, 3, 0, "") != 0) return 9;
        i = i + 1;
    }
    if (v20_open(30, 3, 0, "") != V20_ERR_TOO_MANY_FILES) return 10;
    v20_clall();
    return 1;
}
EOF
t file_open_errors file

cat >load_save_round_trip.c <<'EOF'
#include "t.h"
unsigned char dest[8];
int main() {
    buf[0] = 11;
    buf[1] = 22;
    buf[2] = 33;
    if (v20_save("BLOCK", 8, (unsigned int)&buf[0], (unsigned int)&buf[3]) != 0) return 2;
    if (v20_load_at("BLOCK", 8, (unsigned int)&dest[0]) != 0) return 3;
    if (dest[0] != 11 || dest[2] != 33) return 4;
    if (v20_load_end() != (unsigned int)&dest[3]) return 5;
    buf[1] = 0;
    if (v20_load("BLOCK", 8) != 0) return 6;
    if (buf[1] != 22) return 7;
    if (v20_load_end() != (unsigned int)&buf[3]) return 8;
    return 1;
}
EOF
cat >load_save_round_trip.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    data = s.disk["BLOCK"]
    assert list(data[2:]) == [11, 22, 33], data
    assert s.calls.count("SAVE") == 1 and s.calls.count("LOAD") == 2
EOF
t load_save_round_trip file

cat >load_verify_and_errors.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_verify("PROG", 8) != 0) return 2;
    if (v20_readst() & V20_ST_VERIFY_ERROR) return 3;
    *(unsigned char *)0x6001u = 99;
    if (v20_verify("PROG", 8) != 0) return 4;
    if ((v20_readst() & V20_ST_VERIFY_ERROR) == 0) return 5;
    if (v20_load("NONE", 8) != V20_ERR_FILE_NOT_FOUND) return 6;
    if (v20_load("PROG", 3) != V20_ERR_ILLEGAL_DEVICE) return 7;
    if (v20_load("", 8) != V20_ERR_MISSING_FILE_NAME) return 8;
    if (v20_save("X", 9, 0x6000u, 0x6002u) != V20_ERR_DEVICE_NOT_PRESENT) return 9;
    return 1;
}
EOF
cat >load_verify_and_errors.py <<'EOF'
def setup(s):
    s.disk["PROG"] = bytearray([0x00, 0x60, 1, 2, 3])
    for i, b in enumerate([1, 2, 3]):
        s.mem[0x6000 + i] = b
EOF
t load_verify_and_errors file con

cat >file_calls_vectored.c <<'EOF'
#include "t.h"
int main() {
    if (v20_open(2, 8, 1, "OUT") != 0) return 2;
    if (v20_chkout(2) != 0) return 3;
    v20_chrout(0x00);
    v20_chrout(0x60);
    v20_chrout(7);
    v20_clrchn();
    v20_close(2);
    if (v20_load_at("OUT", 8, (unsigned int)&buf[0]) != 0) return 4;
    if (buf[0] != 7) return 5;
    return 1;
}
EOF
cat >file_calls_vectored.py <<'EOF'
VECTORED = True
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.disk["OUT"]) == bytes([0x00, 0x60, 7]), s.disk
EOF
t file_calls_vectored file

# --- vic20_iec.lib: serial bus ---

cat >iec_listen_sequence.c <<'EOF'
#include "vic20.h"
int main() {
    v20_listen(8);
    v20_second(0x6F);
    v20_ciout(73);
    v20_ciout(13);
    v20_unlsn();
    if (*(unsigned char *)0x90u != 0) return 2;
    v20_listen(9);
    if ((*(unsigned char *)0x90u & V20_ST_DEVICE_NOT_PRESENT) == 0) return 3;
    return 1;
}
EOF
cat >iec_listen_sequence.py <<'EOF'
UNEXPANDED = True
def check(s, ret):
    assert ret == 1, ret
    assert s.iec[:4] == [("LISTEN", 8), ("SECOND", 0x6F), ("CIOUT", 73), ("CIOUT", 13)], s.iec
    assert [c[0] for c in s.iec[4:]] == ["UNLSN", "LISTEN"], s.iec
EOF
t iec_listen_sequence iec

cat >iec_talk_acptr.c <<'EOF'
#include "vic20.h"
int main() {
    v20_talk(8);
    v20_tksa(0x6F);
    if (v20_acptr() != 48) return 2;
    if (*(unsigned char *)0x90u & V20_ST_EOF) return 3;
    if (v20_acptr() != 13) return 4;
    if ((*(unsigned char *)0x90u & V20_ST_EOF) == 0) return 5;
    v20_untlk();
    return 1;
}
EOF
cat >iec_talk_acptr.py <<'EOF'
UNEXPANDED = True
def setup(s):
    s.iec_in = [48, 13]
def check(s, ret):
    assert ret == 1, ret
    assert [c[0] for c in s.iec] == ["TALK", "TKSA", "ACPTR", "ACPTR", "UNTLK"], s.iec
EOF
t iec_talk_acptr iec

# --- vic20_vic.lib: VIC chip ---

cat >vic_colors.c <<'EOF'
#include "vic20.h"
int main() {
    v20_border(V20_BLUE);
    v20_background(V20_LIGHT_ORANGE);
    if (v20_border_color() != V20_BLUE) return 2;
    if (v20_background_color() != V20_LIGHT_ORANGE) return 3;
    v20_border(15);
    if (v20_border_color() != 7) return 4;
    if (v20_background_color() != V20_LIGHT_ORANGE) return 5;
    return 1;
}
EOF
cat >vic_colors.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vic[0x0F] == 0x9F, hex(s.vic[0x0F])
EOF
t vic_colors vic

cat >vic_inverse_aux_volume.c <<'EOF'
#include "vic20.h"
int main() {
    v20_inverse_mode(1);
    if (v20_vic_read(15) & 0x08) return 2;
    v20_inverse_mode(0);
    if ((v20_vic_read(15) & 0x08) == 0) return 3;
    v20_aux_color(V20_PINK);
    v20_volume(9);
    v20_volume(0x1F);
    v20_vic_write(0, 0x0C);
    return 1;
}
EOF
cat >vic_inverse_aux_volume.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vic[0x0F] == 0x1B, hex(s.vic[0x0F])
    assert s.vic_log == [(0x0F, 0x13), (0x0F, 0x1B), (0x0E, 0xA0), (0x0E, 0xA9), (0x0E, 0xAF),
                         (0x00, 0x0C)], s.vic_log
EOF
t vic_inverse_aux_volume vic

cat >vic_sound.c <<'EOF'
#include "vic20.h"
int main() {
    v20_volume(15);
    v20_sound(0, 135 - 128);
    v20_sound(2, 127);
    v20_sound(3, 200);
    v20_sound_stop(2);
    v20_sound_off();
    return 1;
}
EOF
cat >vic_sound.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vic_log == [(0x0E, 0x0F), (0x0A, 0x87), (0x0C, 0xFF), (0x0D, 0xC8), (0x0C, 0),
                         (0x0A, 0), (0x0B, 0), (0x0C, 0), (0x0D, 0), (0x0E, 0)], s.vic_log
EOF
t vic_sound vic

cat >vic_screen_cells_expanded.c <<'EOF'
#include "vic20.h"
int main() {
    v20_poke_char(3, 2, 1, V20_RED);
    if (v20_peek_char(3, 2) != 1) return 2;
    if (v20_peek_color(3, 2) != V20_RED) return 3;
    v20_poke_char(21, 22, 2, V20_GREEN);
    if (v20_peek_char(21, 22) != 2) return 4;
    return 1;
}
EOF
cat >vic_screen_cells_expanded.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x1000 + 47] == 1 and s.color_ram[47] == 2
    assert s.mem[0x1000 + 505] == 2 and s.color_ram[505] == 5
EOF
t vic_screen_cells_expanded vic

cat >vic_screen_cells_at_1e00.c <<'EOF'
#include "vic20.h"
int main() {
    v20_poke_char(0, 0, 8, V20_CYAN);
    v20_poke_char(10, 5, 9, V20_PURPLE);
    if (v20_peek_char(10, 5) != 9) return 2;
    if (v20_peek_color(10, 5) != V20_PURPLE) return 3;
    return 1;
}
EOF
cat >vic_screen_cells_at_1e00.py <<'EOF'
def setup(s):
    s.mem[0x0288] = 0x1E
    s.vic[0x02] = 0x96
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x1E00] == 8 and s.color_ram[0x200] == 3
    assert s.mem[0x1E00 + 120] == 9 and s.color_ram[0x200 + 120] == 4
EOF
t vic_screen_cells_at_1e00 vic

cat >vic_raster_lightpen.c <<'EOF'
#include "vic20.h"
int main() {
    v20_wait_raster(301);
    if (v20_raster() != 302) return 2;
    v20_wait_raster(10);
    if (v20_lightpen_x() != 200) return 3;
    if (v20_lightpen_y() != 77) return 4;
    return 1;
}
EOF
cat >vic_raster_lightpen.py <<'EOF'
def setup(s):
    s.raster = 250
    s.lpx, s.lpy = 200, 77
EOF
t vic_raster_lightpen vic

# --- vic20_io.lib: joystick and paddles ---

cat >joystick_directions.c <<'EOF'
#include "vic20.h"
int main() {
    return v20_joystick();
}
EOF
cat >joystick_directions.py <<'EOF'
UNEXPANDED = True
def setup(s):
    s.joy = 0x01 | 0x10
def check(s, ret):
    assert ret == 0x11, ret
EOF
t joystick_directions io

cat >joystick_all_lines.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_joystick() != 0x1F) return 2;
    return 1;
}
EOF
cat >joystick_all_lines.py <<'EOF'
UNEXPANDED = True
def setup(s):
    s.joy = 0x1F
EOF
t joystick_all_lines io

cat >joystick_idle.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_joystick() != 0) return 2;
    return 1;
}
EOF
cat >joystick_idle.py <<'EOF'
UNEXPANDED = True
EOF
t joystick_idle io

cat >joystick_right_line_needs_input.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_joystick() != V20_JOY_RIGHT) return 2;
    if (*(unsigned char *)0x9122u != 0xFF) return 3;
    if (!v20_paddle_fire(1)) return 4;
    if (v20_paddle_fire(0)) return 5;
    return 1;
}
EOF
cat >joystick_right_line_needs_input.py <<'EOF'
UNEXPANDED = True
def setup(s):
    s.joy = 0x08
def check(s, ret):
    assert ret == 1, ret
    # Every read of VIA 2 port B had bit 7 an input and interrupts off; they are on again after.
    assert s.sei_log and all(ddr & 0x80 == 0 and i for ddr, i in s.sei_log), s.sei_log
    assert not s.mpu.p & 0x04
EOF
t joystick_right_line_needs_input io

cat >paddles.c <<'EOF'
#include "vic20.h"
int main() {
    if (v20_paddle(0) != 17) return 2;
    if (v20_paddle(1) != 230) return 3;
    if (!v20_paddle_fire(0)) return 4;
    if (v20_paddle_fire(1)) return 5;
    return 1;
}
EOF
cat >paddles.py <<'EOF'
UNEXPANDED = True
def setup(s):
    s.potx, s.poty = 17, 230
    s.joy = 0x04
EOF
t paddles io

# --- Known bugs (docs/known-bugs.md): rcc's frame storage at $0200 ---
#
# deep() nests `level` + 1 frames of about 34 bytes each from $0200 up, calls bottom() from the
# innermost one, and checks on the way back out that its locals still hold what it stored
# (returning 2 if not). The depth is a global, so a lost frame byte can't change it.

cat >deep.h <<'EOF'
#include "vic20.h"
int level;
int bottom();
int deep() {
    int blk[16];
    int r;
    blk[0] = level;
    blk[15] = level;
    if (level == 0) {
        r = bottom();
    } else {
        level = level - 1;
        r = deep();
        level = level + 1;
    }
    if (blk[0] != level || blk[15] != level) return 2;
    return r;
}
EOF

cat >known_bug_frames_overwrite_cinv.c <<'EOF'
#include "deep.h"
int bottom() {
    return 1;
}
int main() {
    level = 9;
    deep();
    v20_puts("DONE");
    return 1;
}
EOF
cat >known_bug_frames_overwrite_cinv.py <<'EOF'
UNEXPANDED = True
VECTORED = True
IRQ = 200
EXPECT_ERROR = "CINV at $0314 was overwritten"
EOF
t known_bug_frames_overwrite_cinv

cat >known_bug_frames_overwrite_keylog.c <<'EOF'
#include "deep.h"
int bottom() {
    return v20_getch();
}
int main() {
    level = 4;
    deep();
    return 1;
}
EOF
cat >known_bug_frames_overwrite_keylog.py <<'EOF'
UNEXPANDED = True
VECTORED = True
IRQ = 20000
def setup(s):
    s.typed = [65]
EXPECT_ERROR = "KEYLOG at $028F was overwritten"
EOF
t known_bug_frames_overwrite_keylog

cat >known_bug_frames_overwrite_file_table.c <<'EOF'
#include "deep.h"
int bottom() {
    return 1;
}
int main() {
    if (v20_open(2, 8, 2, "LOG,S,W") != 0) return 2;
    level = 3;
    deep();
    return v20_chkout(2);
}
EOF
cat >known_bug_frames_overwrite_file_table.py <<'EOF'
def check(s, ret):
    assert ret == 3, "CHKOUT no longer fails with FILE NOT OPEN: %r" % ret
EOF
t known_bug_frames_overwrite_file_table file

cat >known_bug_frames_reach_unpopulated_ram.c <<'EOF'
#include "deep.h"
int bottom() {
    return 1;
}
int main() {
    level = 20;
    return deep();
}
EOF
cat >known_bug_frames_reach_unpopulated_ram.py <<'EOF'
UNEXPANDED = True
def check(s, ret):
    assert ret == 2, "a local past $03FF read back what was stored: %r" % ret
    assert min(s.lost_writes) >= 0x0400 and max(s.lost_writes) < 0x1000, s.lost_writes
EOF
t known_bug_frames_reach_unpopulated_ram

echo "$pass passed"
exit $fail
