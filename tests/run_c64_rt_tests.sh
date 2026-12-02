#!/usr/bin/env bash
# Tests src/rt/c64/ (c64.c, c64_sys.c, c64_file.c, c64_iec.c, c64_sid.c, c64_vic.c, c64_cia.c)
# on py65's 6502 core through tests/c64_sim.py, a model of the KERNAL calls and the SID, VIC-II
# and CIA registers written from the Commodore 64 Programmer's Reference Guide.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the C64Sim before
# the program starts, and an optional check(s, ret) run after it halts (by default ret must be
# 1). A snippet that sets EXPECT_ERROR expects the run to fail with a message containing it. A
# snippet that sets VECTORED/IRQ runs with the real jump table and RAM vectors and a periodic
# interrupt, and one that sets PORT (and optionally PORT_INPUTS) with $0000/$0001 as the 6510
# I/O port (see c64_sim.py). A snippet that defines run(s) runs and checks the program itself.
#
# Usage: tests/run_c64_rt_tests.sh [path/to/rcc]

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
C64_DIR="$ROOT_DIR/src/rt/c64"
LIBS="c64 c64_sys c64_file c64_iec c64_sid c64_vic c64_cia"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$C64_DIR"/*.h "$C64_DIR"/*.c .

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
from c64_sim import C64Sim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = C64Sim(sys.argv[1], base=ns.get("BASE", 0x0801), vectored=ns.get("VECTORED", False),
           irq=ns.get("IRQ", 0), port=ns.get("PORT", False), port_inputs=ns.get("PORT_INPUTS", 0x17))
if "setup" in ns:
    ns["setup"](s)
if "run" in ns:
    ns["run"](s)
    sys.exit(0)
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

# t NAME [lib...]: builds NAME.c, links it at $0801 with c64.o and the named c64_<lib>.o
# objects, and runs NAME.py's snippet.
t() {
    local name="$1"
    shift
    local objs=(c64_6502.o)
    for lib in "$@"; do objs+=("c64_${lib}_6502.o"); done
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=6502 --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=6502 --format=raw --base='$0801' --out="$name.flat" \
            "$name.o" "${objs[@]}" >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        ok "$name"
    else
        bad "$name" "$name.log"
    fi
}

cat >t.h <<'EOF'
#include "c64.h"
char line[40];
unsigned char buf[64];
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

# --- Assembler: X/Y loads and stores, which every X/Y-returning KERNAL call relies on ---

cat >asm_x_y_round_trip.c <<'EOF'
unsigned char cx_cell;
unsigned char cy_cell;
unsigned char src;
int main() {
    src = 77;
    asm {
        ldxi 165
        ldyi 90
        stx g_cx_cell
        sty g_cy_cell
    }
    if (cx_cell != 165 || cy_cell != 90) return 2;
    asm {
        ldx g_src
        stx g_cy_cell
    }
    if (cy_cell != 77) return 3;
    return 1;
}
EOF
t asm_x_y_round_trip

cat >kernal_returns_x_y_carry.c <<'EOF'
#include "t.h"
int main() {
    c64_kernal(C64_IOBASE, 0, 0, 0, 0);
    if (c64_kernal_x() != 0x00 || c64_kernal_y() != 0xDC) return 2;
    c64_kernal(C64_CHKIN, 0, 9, 0, 0);
    if (!c64_kernal_carry()) return 3;
    c64_kernal(C64_CLRCHN, 0, 0, 0, 0);
    if (c64_kernal_carry()) return 4;
    c64_kernal(C64_PLOT, 0, 7, 12, 0);
    c64_kernal(C64_PLOT, 0, 0, 0, 1);
    if (c64_kernal_x() != 7 || c64_kernal_y() != 12) return 5;
    return 1;
}
EOF
t kernal_returns_x_y_carry

# --- Console ---

cat >console_output_sequence.c <<'EOF'
#include "t.h"
int main() {
    c64_clrscr();
    c64_textcolor(C64_RED);
    c64_puts("HI");
    c64_crout();
    c64_textcolor(C64_LIGHT_GREY);
    c64_home();
    return 1;
}
EOF
cat >console_output_sequence.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.out == [147, 28, 72, 73, 13, 155, 19], s.out
EOF
t console_output_sequence

cat >console_output_vectored.c <<'EOF'
#include "t.h"
int main() {
    c64_puts("OK");
    c64_crout();
    return 1;
}
EOF
cat >console_output_vectored.py <<'EOF'
VECTORED = True
IRQ = 150
def check(s, ret):
    assert ret == 1, ret
    assert s.out == [79, 75, 13], s.out
    assert s.irqs > 0
EOF
t console_output_vectored

cat >vectored_detects_clobbered_vector.c <<'EOF'
#include "t.h"
int main() {
    *(unsigned char *)0x0326u = 0;
    c64_chrout(65);
    return 1;
}
EOF
cat >vectored_detects_clobbered_vector.py <<'EOF'
VECTORED = True
EXPECT_ERROR = "IBSOUT at $0326 was overwritten"
EOF
t vectored_detects_clobbered_vector

cat >getin_and_getch.c <<'EOF'
#include "t.h"
int main() {
    if (c64_getin() != 0) return 2;
    if (c64_getch() != 65) return 3;
    if (c64_getch() != 66) return 4;
    return 1;
}
EOF
cat >getin_and_getch.py <<'EOF'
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
#include "t.h"
int main() {
    if (c64_checkstop()) return 2;
    *(unsigned char *)0x91u = 0x7F;
    if (!c64_checkstop()) return 3;
    if (c64_getin() != 0) return 4;
    return 1;
}
EOF
cat >checkstop_down_and_up.py <<'EOF'
def setup(s):
    s.mem[0x91] = 0xFF
    s.mem[0x277], s.mem[0xC6] = 65, 1
EOF
t checkstop_down_and_up

cat >chrin_readline.c <<'EOF'
#include "t.h"
int main() {
    if (c64_readline(&line[0], 20) != 5) return 2;
    if (!same(&line[0], "HELLO")) return 3;
    if (c64_readline(&line[0], 3) != 3) return 4;
    if (!same(&line[0], "ABC")) return 5;
    if (c64_chrin() != 88) return 6;
    if (c64_chrin() != 13) return 7;
    return 1;
}
EOF
cat >chrin_readline.py <<'EOF'
def setup(s):
    s.lines = ["HELLO", "ABCDEF", "X"]
EOF
t chrin_readline

cat >cursor_plot_and_screen.c <<'EOF'
#include "t.h"
int main() {
    if (c64_screen_cols() != 40 || c64_screen_rows() != 25) return 2;
    c64_gotoxy(5, 10);
    if (c64_wherex() != 5 || c64_wherey() != 10) return 3;
    c64_puts("AB");
    if (c64_wherex() != 7 || c64_wherey() != 10) return 4;
    c64_crout();
    if (c64_wherex() != 0 || c64_wherey() != 11) return 5;
    return 1;
}
EOF
cat >cursor_plot_and_screen.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.calls.count("PLOT") == 7 and s.calls.count("SCREEN") == 2, s.calls
EOF
t cursor_plot_and_screen

# --- System: clock, memory bounds, vectors, init ---

cat >jiffy_clock_set_read.c <<'EOF'
#include "t.h"
int main() {
    c64_settim(0x123456);
    if (c64_rdtim() != 0x123456) return 2;
    c64_udtim();
    if (c64_rdtim() != 0x123457) return 3;
    c64_settim(0);
    if (c64_rdtim() != 0) return 4;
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
#include "t.h"
int main() {
    unsigned long t0;
    c64_settim(0x00FFFE);
    t0 = c64_rdtim();
    while (c64_rdtim() < t0 + 3) {
    }
    if (c64_rdtim() < 0x010001) return 2;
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

cat >memory_bounds.c <<'EOF'
#include "t.h"
int main() {
    if (c64_memtop() != 0xA000u) return 2;
    if (c64_membot() != 0x0800) return 3;
    c64_set_memtop(0x9000u);
    c64_set_membot(0x1000);
    if (c64_memtop() != 0x9000u) return 4;
    if (c64_membot() != 0x1000) return 5;
    if (c64_iobase() != 0xDC00u) return 6;
    return 1;
}
EOF
cat >memory_bounds.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.word(0x0283) == 0x9000 and s.word(0x0281) == 0x1000
EOF
t memory_bounds sys

cat >vectors_read_write_restore.c <<'EOF'
#include "t.h"
int main() {
    c64_vector_read(&buf[0]);
    if (buf[0] != 0x31 || buf[1] != 0xEA) return 2;
    if (buf[18] != 0xCA || buf[19] != 0xF1) return 3;
    buf[0] = 0x00;
    buf[1] = 0xC0;
    c64_vector_write(&buf[0]);
    if (*(unsigned char *)0x0315u != 0xC0) return 4;
    c64_restor();
    if (*(unsigned char *)0x0315u != 0xEA) return 5;
    return 1;
}
EOF
t vectors_read_write_restore sys

cat >messages_and_init_calls.c <<'EOF'
#include "t.h"
int main() {
    c64_setmsg(0xC0);
    c64_settmo(0x80);
    c64_cint();
    c64_ioinit();
    c64_scnkey();
    return 1;
}
EOF
cat >messages_and_init_calls.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x9D] == 0xC0 and s.mem[0x0285] == 0x80
    assert s.calls == ["SETMSG", "SETTMO", "CINT", "IOINIT", "SCNKEY"], s.calls
    assert s.out == [147]
EOF
t messages_and_init_calls sys

# --- Logical files ---

cat >file_write_then_read.c <<'EOF'
#include "t.h"
int main() {
    if (c64_open(2, 8, 2, "DATA,S,W") != 0) return 2;
    if (c64_chkout(2) != 0) return 3;
    c64_puts("ONE");
    c64_crout();
    c64_puts("TWO");
    c64_clrchn();
    c64_puts("!");
    c64_close(2);
    if (c64_open(3, 8, 2, "DATA,S,R") != 0) return 4;
    if (c64_chkin(3) != 0) return 5;
    if (c64_readline(&line[0], 20) != 3 || !same(&line[0], "ONE")) return 6;
    if (c64_readst() != 0) return 7;
    if (c64_readline(&line[0], 20) != 3 || !same(&line[0], "TWO")) return 8;
    if ((c64_readst() & C64_ST_EOF) == 0) return 9;
    c64_clrchn();
    c64_close(3);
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
t file_write_then_read file

cat >file_tables_in_kernal_memory.c <<'EOF'
#include "t.h"
int main() {
    c64_setlfs(5, 8, 3);
    c64_setnam("LOG,S,W");
    if (c64_open_file() != 0) return 2;
    if (c64_open(4, 3, 0, "") != 0) return 3;
    if (*(unsigned char *)0x98u != 2) return 4;
    if (*(unsigned char *)0x0259u != 5 || *(unsigned char *)0x0263u != 8) return 5;
    if (*(unsigned char *)0x026Du != 0x63) return 6;
    if (*(unsigned char *)0x025Au != 4 || *(unsigned char *)0x0264u != 3) return 7;
    c64_clall();
    if (*(unsigned char *)0x98u != 0) return 8;
    if (c64_chkout(5) != C64_ERR_FILE_NOT_OPEN) return 9;
    return 1;
}
EOF
t file_tables_in_kernal_memory file

cat >file_open_errors.c <<'EOF'
#include "t.h"
int main() {
    unsigned char i;
    if (c64_chkin(9) != C64_ERR_FILE_NOT_OPEN) return 2;
    if (c64_open(1, 8, 2, "A,S,W") != 0) return 3;
    if (c64_open(1, 8, 2, "B,S,W") != C64_ERR_FILE_OPEN) return 4;
    if (c64_chkin(1) != C64_ERR_NOT_INPUT_FILE) return 5;
    if (c64_open(2, 9, 2, "C") != C64_ERR_DEVICE_NOT_PRESENT) return 6;
    if (c64_open(3, 0, 0, "") != 0) return 7;
    if (c64_chkout(3) != C64_ERR_NOT_OUTPUT_FILE) return 8;
    i = 10;
    while (i < 18) {
        if (c64_open(i, 3, 0, "") != 0) return 9;
        i = i + 1;
    }
    if (c64_open(30, 3, 0, "") != C64_ERR_TOO_MANY_FILES) return 10;
    c64_clall();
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
    if (c64_save("BLOCK", 8, (int)&buf[0], (int)&buf[3]) != 0) return 2;
    if (c64_load_at("BLOCK", 8, (int)&dest[0]) != 0) return 3;
    if (dest[0] != 11 || dest[2] != 33) return 4;
    if (c64_load_end() != (int)&dest[3]) return 5;
    buf[1] = 0;
    if (c64_load("BLOCK", 8) != 0) return 6;
    if (buf[1] != 22) return 7;
    if (c64_load_end() != (int)&buf[3]) return 8;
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
#include "t.h"
int main() {
    if (c64_verify("PROG", 8) != 0) return 2;
    if (c64_readst() & C64_ST_VERIFY_ERROR) return 3;
    *(unsigned char *)0xC001u = 99;
    if (c64_verify("PROG", 8) != 0) return 4;
    if ((c64_readst() & C64_ST_VERIFY_ERROR) == 0) return 5;
    if (c64_load("NONE", 8) != C64_ERR_FILE_NOT_FOUND) return 6;
    if (c64_load("PROG", 3) != C64_ERR_ILLEGAL_DEVICE) return 7;
    if (c64_load("", 8) != C64_ERR_MISSING_FILE_NAME) return 8;
    if (c64_save("X", 9, 0xC000u, 0xC002u) != C64_ERR_DEVICE_NOT_PRESENT) return 9;
    return 1;
}
EOF
cat >load_verify_and_errors.py <<'EOF'
def setup(s):
    s.disk["PROG"] = bytearray([0x00, 0xC0, 1, 2, 3])
    for i, b in enumerate([1, 2, 3]):
        s.mem[0xC000 + i] = b
EOF
t load_verify_and_errors file

cat >file_calls_vectored.c <<'EOF'
#include "t.h"
int main() {
    if (c64_open(2, 8, 1, "OUT") != 0) return 2;
    if (c64_chkout(2) != 0) return 3;
    c64_chrout(0x00);
    c64_chrout(0xC0);
    c64_chrout(7);
    c64_clrchn();
    c64_close(2);
    if (c64_load_at("OUT", 8, (int)&buf[0]) != 0) return 4;
    if (buf[0] != 7) return 5;
    return 1;
}
EOF
cat >file_calls_vectored.py <<'EOF'
VECTORED = True
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.disk["OUT"]) == bytes([0x00, 0xC0, 7]), s.disk
EOF
t file_calls_vectored file

# --- Serial bus ---

cat >iec_listen_sequence.c <<'EOF'
#include "t.h"
int main() {
    c64_listen(8);
    c64_second(0x6F);
    c64_ciout(73);
    c64_ciout(13);
    c64_unlsn();
    if (c64_readst() != 0) return 2;
    c64_listen(9);
    if ((c64_readst() & C64_ST_DEVICE_NOT_PRESENT) == 0) return 3;
    return 1;
}
EOF
cat >iec_listen_sequence.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.iec[:5] == [("LISTEN", 8), ("SECOND", 0x6F), ("CIOUT", 73), ("CIOUT", 13), ("UNLSN", 0)], s.iec
EOF
t iec_listen_sequence iec

cat >iec_talk_acptr.c <<'EOF'
#include "t.h"
int main() {
    c64_talk(8);
    c64_tksa(0x6F);
    if (c64_acptr() != 48) return 2;
    if (c64_readst() & C64_ST_EOF) return 3;
    if (c64_acptr() != 13) return 4;
    if ((c64_readst() & C64_ST_EOF) == 0) return 5;
    c64_untlk();
    return 1;
}
EOF
cat >iec_talk_acptr.py <<'EOF'
def setup(s):
    s.iec_in = [48, 13]
def check(s, ret):
    assert ret == 1, ret
    assert [c[0] for c in s.iec] == ["TALK", "TKSA", "ACPTR", "ACPTR", "UNTLK"], s.iec
EOF
t iec_talk_acptr iec

# --- SID ---

cat >sid_voice_setup.c <<'EOF'
#include "t.h"
int main() {
    c64_sid_freq(0, 0x1CD6);
    c64_sid_pulse(1, 0x0F80);
    c64_sid_adsr(2, 1, 2, 12, 9);
    c64_sid_control(2, C64_SID_PULSE | C64_SID_GATE);
    c64_sid_pulse(0, 0xFFFF);
    return 1;
}
EOF
cat >sid_voice_setup.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.sid_log == [(0, 0xD6), (1, 0x1C), (9, 0x80), (10, 0x0F), (19, 0x12), (20, 0xC9),
                         (18, 0x41), (2, 0xFF), (3, 0x0F)], s.sid_log
EOF
t sid_voice_setup sid

cat >sid_filter_volume_reset.c <<'EOF'
#include "t.h"
int main() {
    c64_sid_filter(0x7FF, 15, 1);
    c64_sid_volume(C64_SID_LOWPASS | C64_SID_VOICE3_OFF, 15);
    c64_sid_reset();
    return 1;
}
EOF
cat >sid_filter_volume_reset.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.sid_log[:4] == [(21, 7), (22, 0xFF), (23, 0xF1), (24, 0x9F)], s.sid_log
    assert s.sid_log[4:] == [(r, 0) for r in range(25)], s.sid_log
EOF
t sid_filter_volume_reset sid

cat >sid_readable_registers.c <<'EOF'
#include "t.h"
int main() {
    if (c64_sid_osc3() != 0x5A) return 2;
    if (c64_sid_env3() != 0xA5) return 3;
    if (c64_sid_potx() != 255) return 4;
    return 1;
}
EOF
cat >sid_readable_registers.py <<'EOF'
def setup(s):
    s.osc3, s.env3 = 0x5A, 0xA5
def check(s, ret):
    assert ret == 1, ret
    assert s.sid_log == []
EOF
t sid_readable_registers sid

# --- VIC-II ---

cat >vic_colors.c <<'EOF'
#include "t.h"
int main() {
    c64_border(C64_BLUE);
    c64_background(C64_BLACK);
    c64_background_n(2, C64_YELLOW);
    if (c64_border_color() != C64_BLUE) return 2;
    if (c64_background_color() != C64_BLACK) return 3;
    if ((c64_vic_read(35) & 15) != C64_YELLOW) return 4;
    return 1;
}
EOF
cat >vic_colors.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert (s.vic[0x20], s.vic[0x21], s.vic[0x23]) == (6, 0, 7), s.vic
EOF
t vic_colors vic

cat >vic_screen_cells.c <<'EOF'
#include "t.h"
int main() {
    c64_poke_char(3, 2, 1, C64_RED);
    if (c64_peek_char(3, 2) != 1) return 2;
    if (c64_peek_color(3, 2) != C64_RED) return 3;
    c64_set_hibase(0xC0);
    c64_poke_char(39, 24, 2, C64_GREEN);
    if (c64_peek_char(39, 24) != 2) return 4;
    return 1;
}
EOF
cat >vic_screen_cells.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x0400 + 83] == 1 and s.color_ram[83] == 2
    assert s.mem[0xC000 + 999] == 2 and s.color_ram[999] == 5
    assert s.mem[0x0288] == 0xC0
EOF
t vic_screen_cells vic

cat >vic_sprites.c <<'EOF'
#include "t.h"
int main() {
    c64_sprite_pos(2, 300, 100);
    c64_sprite_pos(0, 24, 50);
    c64_sprite_enable(2, 1);
    c64_sprite_enable(0, 1);
    c64_sprite_color(2, C64_WHITE);
    c64_sprite_pointer(2, 13);
    c64_sprite_expand(2, 1, 0);
    c64_sprite_multicolor(2, 1);
    c64_sprite_multicolors(C64_RED, C64_CYAN);
    c64_sprite_behind(0, 1);
    c64_sprite_enable(0, 0);
    c64_sprite_pos(2, 255, 100);
    return 1;
}
EOF
cat >vic_sprites.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    v = s.vic
    assert (v[4], v[5], v[0], v[1]) == (255, 100, 24, 50), v
    assert v[0x10] == 0 and v[0x15] == 0x04 and v[0x29] == 1
    assert v[0x1D] == 0x04 and v[0x17] == 0 and v[0x1C] == 0x04
    assert (v[0x25], v[0x26], v[0x1B]) == (2, 3, 1)
    assert s.mem[0x07FA] == 13
EOF
t vic_sprites vic

cat >vic_sprite_x_msb.c <<'EOF'
#include "t.h"
int main() {
    c64_sprite_pos(7, 344, 200);
    if ((c64_vic_read(16) & 0x80) == 0) return 2;
    if (c64_vic_read(14) != 88) return 3;
    c64_sprite_pos(7, 10, 200);
    if (c64_vic_read(16) & 0x80) return 4;
    return 1;
}
EOF
t vic_sprite_x_msb vic

cat >vic_collisions_raster_lightpen.c <<'EOF'
#include "t.h"
int main() {
    if (c64_sprite_collisions() != 0x03) return 2;
    if (c64_sprite_collisions() != 0) return 3;
    if (c64_sprite_bg_collisions() != 0x80) return 4;
    c64_wait_raster(300);
    if (c64_raster() != 301) return 5;
    if (c64_lightpen_x() != 200) return 6;
    if (c64_lightpen_y() != 77) return 7;
    return 1;
}
EOF
cat >vic_collisions_raster_lightpen.py <<'EOF'
def setup(s):
    s.collide, s.bgcollide = 0x03, 0x80
    s.raster = 250
    s.lpx, s.lpy = 100, 77
EOF
t vic_collisions_raster_lightpen vic

cat >vic_modes_bank_memory.c <<'EOF'
#include "t.h"
int main() {
    c64_bitmap_mode(1);
    c64_extended_color_mode(1);
    c64_extended_color_mode(0);
    c64_multicolor_mode(1);
    c64_screen_on(0);
    c64_vic_bank(2);
    c64_vic_memory(1, 2);
    return 1;
}
EOF
cat >vic_modes_bank_memory.py <<'EOF'
def setup(s):
    s.vic[0x11], s.vic[0x16] = 0x1B, 0xC8
def check(s, ret):
    assert ret == 1, ret
    assert s.vic[0x11] & 0x70 == 0x20, hex(s.vic[0x11])
    assert s.vic[0x16] == 0xD8, hex(s.vic[0x16])
    assert s.cia2[0] & 3 == 1 and s.cia2[2] & 3 == 3, s.cia2
    assert s.vic[0x18] == 0x14, hex(s.vic[0x18])
EOF
t vic_modes_bank_memory vic

# --- CIA: joysticks, paddles, time of day ---

cat >joystick_ports.c <<'EOF'
#include "t.h"
int main() {
    if (c64_joystick(2) != (C64_JOY_UP | C64_JOY_FIRE)) return 2;
    if (c64_joystick(1) != C64_JOY_LEFT) return 3;
    return 1;
}
EOF
cat >joystick_ports.py <<'EOF'
def setup(s):
    s.joy2 = 0x11
    s.joy1 = 0x04
EOF
t joystick_ports cia

cat >joystick_idle.c <<'EOF'
#include "t.h"
int main() {
    if (c64_joystick(1) != 0) return 2;
    if (c64_joystick(2) != 0) return 3;
    return 1;
}
EOF
t joystick_idle cia

cat >paddles_select_port.c <<'EOF'
#include "t.h"
int main() {
    if (c64_paddle(1, 0) != 0x80) return 2;
    if (c64_paddle(2, 1) != 0x33) return 3;
    if (c64_paddle(2, 0) != 0x10) return 4;
    if (!c64_paddle_fire(1, 1)) return 5;
    if (c64_paddle_fire(1, 0)) return 6;
    if (!c64_paddle_fire(2, 0)) return 7;
    return 1;
}
EOF
cat >paddles_select_port.py <<'EOF'
def setup(s):
    s.paddles = {(1, 0): 0x80, (2, 1): 0x33, (2, 0): 0x10, (1, 1): 0x01}
    s.joy1 = 0x08
    s.joy2 = 0x04
def check(s, ret):
    assert ret == 1, ret
    assert s.cia1[0] == 0x7F and s.cia1[2] == 0xFF, s.cia1
EOF
t paddles_select_port cia

cat >tod_clock_order.c <<'EOF'
#include "t.h"
int main() {
    buf[0] = 0x91;
    buf[1] = 0x30;
    buf[2] = 0x15;
    buf[3] = 0x04;
    c64_tod_write(&buf[0]);
    buf[0] = 0;
    buf[3] = 0;
    c64_tod_read(&buf[0]);
    if (buf[0] != 0x91 || buf[1] != 0x30 || buf[2] != 0x15 || buf[3] != 0x04) return 2;
    return 1;
}
EOF
cat >tod_clock_order.py <<'EOF'
def setup(s):
    s.cia1[0x0F] = 0x80
def check(s, ret):
    assert ret == 1, ret
    assert s.tod_log == [("w", 0x0B), ("w", 0x0A), ("w", 0x09), ("w", 0x08),
                         ("r", 0x0B), ("r", 0x0A), ("r", 0x09), ("r", 0x08)], s.tod_log
    assert s.cia1[0x0F] == 0
EOF
t tod_clock_order cia

cat >cia_registers.c <<'EOF'
#include "t.h"
int main() {
    c64_cia_write(2, 3, 0x0F);
    c64_cia_write(1, 4, 0x25);
    if (c64_cia_read(2, 3) != 0x0F) return 2;
    if (c64_cia_read(1, 4) != 0x25) return 3;
    if (c64_cia_read(1, 0) != 0x7F) return 4;
    return 1;
}
EOF
cat >cia_registers.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cia2[3] == 0x0F and s.cia1[4] == 0x25
EOF
t cia_registers cia

# --- Single-file build: every .c file #included into one --format=raw program (at its default
# $0600 base, since --base needs --link) ---

cat >single_file_build.c <<'EOF'
#include "c64.c"
#include "c64_sys.c"
#include "c64_file.c"
#include "c64_iec.c"
#include "c64_sid.c"
#include "c64_vic.c"
#include "c64_cia.c"
int main() {
    c64_puts("OK");
    c64_border(C64_RED);
    c64_sid_volume(0, 15);
    c64_settim(5);
    if (c64_rdtim() != 5) return 2;
    if (c64_joystick(2) != 0) return 3;
    return 1;
}
EOF
cat >single_file_build.py <<'EOF'
BASE = 0x0600
def check(s, ret):
    assert ret == 1, ret
    assert s.out == [79, 75] and s.vic[0x20] == 2 and s.sid[24] == 15
EOF
if "$RCC" --target=6502 --format=raw --out=single_file_build.flat single_file_build.c \
        >single_file_build.log 2>&1 && [ ! -s single_file_build.log ] \
    && python3 drive.py single_file_build.flat single_file_build.py "$SCRIPT_DIR" >>single_file_build.log 2>&1; then
    ok single_file_build
else
    bad single_file_build single_file_build.log
fi

# Known bugs (docs/known-bugs.md): rcc's 6502 zero page starts at $0000, on the 6510's I/O port,
# and its frame storage at $0200, on the KERNAL's work area. These reproduce them and fail once
# they are fixed.

cat >known_bug_ptr_on_6510_port.c <<'EOF'
#include "t.h"
int main() {
    c64_clrscr();
    c64_puts("HELLO, WORLD!");
    c64_crout();
    return 1;
}
EOF
cat >known_bug_ptr_on_6510_port.py <<'EOF'
PORT = True
def run(s):
    try:
        s.run(steps=400_000)
    except RuntimeError as e:
        print("program broken:", e)
        return
    assert bytes(s.out) != b"\x93HELLO, WORLD!\r", s.out
    print("program printed", s.out)
EOF
t known_bug_ptr_on_6510_port

cat >known_bug_ptr_on_6510_port_any_inputs.c <<'EOF'
#include "t.h"
int main() {
    c64_clrscr();
    c64_puts("HELLO, WORLD!");
    c64_crout();
    return 1;
}
EOF
cat >known_bug_ptr_on_6510_port_any_inputs.py <<'EOF'
PORT = True
PORT_INPUTS = 0xFF
def run(s):
    try:
        s.run(steps=400_000)
    except RuntimeError as e:
        print("program broken:", e)
        return
    assert bytes(s.out) != b"\x93HELLO, WORLD!\r", s.out
    print("program printed", s.out)
EOF
t known_bug_ptr_on_6510_port_any_inputs

cat >known_bug_frames_overwrite_cinv.c <<'EOF'
#include "t.h"
int fill() {
    unsigned char block[280];
    int i;
    i = 0;
    while (i < 280) {
        block[i] = 0;
        i = i + 1;
    }
    return block[0];
}
int main() {
    fill();
    c64_puts("DONE");
    return 1;
}
EOF
cat >known_bug_frames_overwrite_cinv.py <<'EOF'
VECTORED = True
IRQ = 200
EXPECT_ERROR = "CINV at $0314 was overwritten"
EOF
t known_bug_frames_overwrite_cinv

cat >known_bug_frames_overwrite_ibsout.c <<'EOF'
#include "t.h"
int fill() {
    unsigned char block[320];
    int i;
    i = 0;
    while (i < 320) {
        block[i] = 0;
        i = i + 1;
    }
    return block[0];
}
int main() {
    fill();
    c64_puts("DONE");
    return 1;
}
EOF
cat >known_bug_frames_overwrite_ibsout.py <<'EOF'
VECTORED = True
EXPECT_ERROR = "IBSOUT at $0326 was overwritten"
EOF
t known_bug_frames_overwrite_ibsout

cat >known_bug_keypress_corrupts_frame.c <<'EOF'
#include "t.h"
int wait_key() {
    unsigned char block[130];
    int i;
    unsigned char k;
    i = 0;
    while (i < 130) {
        block[i] = 0;
        i = i + 1;
    }
    k = c64_getch();
    i = 0;
    while (i < 130) {
        if (block[i] != 0) return 2;
        i = i + 1;
    }
    return 1;
}
int main() {
    return wait_key();
}
EOF
cat >known_bug_keypress_corrupts_frame.py <<'EOF'
VECTORED = True
IRQ = 20000
def setup(s):
    s.typed = [65]
def check(s, ret):
    assert ret == 2, "a keypress no longer lands in a live frame: %r" % ret
EOF
t known_bug_keypress_corrupts_frame

cat >known_bug_frames_overwrite_keylog.c <<'EOF'
#include "t.h"
int wait_key() {
    unsigned char block[160];
    int i;
    unsigned char k;
    i = 0;
    while (i < 160) {
        block[i] = 0;
        i = i + 1;
    }
    k = c64_getch();
    i = 0;
    while (i < 160) {
        if (block[i] != 0) return 2;
        i = i + 1;
    }
    return 1;
}
int main() {
    return wait_key();
}
EOF
cat >known_bug_frames_overwrite_keylog.py <<'EOF'
VECTORED = True
IRQ = 20000
def setup(s):
    s.typed = [65]
EXPECT_ERROR = "KEYLOG at $028F was overwritten"
EOF
t known_bug_frames_overwrite_keylog

cat >known_bug_frames_overwrite_file_table.c <<'EOF'
#include "t.h"
int scratch() {
    unsigned char block[120];
    int i;
    i = 0;
    while (i < 120) {
        block[i] = 0;
        i = i + 1;
    }
    return block[0];
}
int main() {
    if (c64_open(2, 8, 2, "LOG,S,W") != 0) return 2;
    scratch();
    return c64_chkout(2);
}
EOF
cat >known_bug_frames_overwrite_file_table.py <<'EOF'
def check(s, ret):
    assert ret == 3, "CHKOUT no longer fails with FILE NOT OPEN: %r" % ret
EOF
t known_bug_frames_overwrite_file_table file

echo "$pass passed"
exit $fail
