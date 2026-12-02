#!/usr/bin/env bash
# Tests src/rt/bbc/ (bbc.c, bbc_vdu.c, bbc_sys.c, bbc_word.c, bbc_file.c,
# bbc_args.c) on py65's 6502 core through tests/bbc_sim.py, a model of the
# BBC Micro's MOS calls written from the Advanced User Guide.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on
# the BbcSim before the program starts, and an optional check(s, ret) run
# after it halts (by default ret must be 1). A snippet that sets
# EXPECT_ERROR expects the run to fail with a message containing it. A
# snippet that sets VECTORED/IRQ runs with MOS 1.20's real vectored entry
# points and a periodic timer interrupt (see bbc_sim.py).
#
# Usage: tests/run_bbc_rt_tests.sh [path/to/rcc]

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
BBC_DIR="$ROOT_DIR/src/rt/bbc"
LIBS="bbc bbc_vdu bbc_sys bbc_word bbc_file bbc_args"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$BBC_DIR"/*.h "$BBC_DIR"/*.c .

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
from bbc_sim import BbcSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = BbcSim(sys.argv[1], vectored=ns.get("VECTORED", False), irq=ns.get("IRQ", 0))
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

# t NAME [lib...]: builds NAME.c, links it at $1900 (PAGE with DFS) with bbc.o
# and the named bbc_<lib>.o objects, and runs NAME.py's snippet.
t() {
    local name="$1"
    shift
    local objs=(bbc_6502.o)
    for lib in "$@"; do objs+=("bbc_${lib}_6502.o"); done
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=6502 --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=6502 --format=raw --base='$1900' --out="$name.flat" \
            "$name.o" "${objs[@]}" >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        ok "$name"
    else
        bad "$name" "$name.log"
    fi
}

cat >t.h <<'EOF'
#include "bbc.h"
char line[40];
unsigned char def[8];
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

# --- Assembler: absolute stx, which every X-returning OSBYTE wrapper relies on ---

cat >asm_stx_stores_x.c <<'EOF'
unsigned char cell;
int main() {
    asm {
        ldxi 165
        stx g_cell
    }
    if (cell != 165) return 2;
    return 1;
}
EOF
t asm_stx_stores_x

cat >asm_stx_after_osbyte.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_osbyte(0, 1, 0) != 1) return 2;
    if (bbc_osbyte(134, 0, 0) != 7) return 3;
    if (bbc_osbyte_y() != 4) return 4;
    return 1;
}
EOF
cat >asm_stx_after_osbyte.py <<'EOF'
def setup(s):
    s.tx, s.ty = 7, 4
EOF
t asm_stx_after_osbyte

# --- Console/screen output ---

cat >vdu_text_sequences.c <<'EOF'
#include "t.h"
int main() {
    bbc_cls();
    bbc_gotoxy(3, 5);
    bbc_textcolour(129);
    bbc_puts("HI");
    bbc_osasci(13);
    bbc_osasci(65);
    bbc_newline();
    bbc_home();
    return 1;
}
EOF
cat >vdu_text_sequences.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.out == [12, 31, 3, 5, 17, 129, 72, 73, 10, 13, 65, 10, 13, 30], s.out
    assert s.screen[(3, 5)] == 72 and s.screen[(4, 5)] == 73
EOF
t vdu_text_sequences

cat >vdu_graphics_sequences.c <<'EOF'
#include "t.h"
int main() {
    bbc_mode(1);
    bbc_graphicscolour(0, 2);
    bbc_move(100, 200);
    bbc_draw(1000, -10);
    bbc_plot(85, 640, 512);
    return 1;
}
EOF
cat >vdu_graphics_sequences.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mode == 1
    assert s.vdu == [(22, 1), (18, 0, 2), (25, 4, 100, 0, 200, 0), (25, 5, 0xE8, 3, 0xF6, 0xFF),
                     (25, 85, 128, 2, 0, 2)], s.vdu
    assert s.gprev == (1000, -10) and s.gcur == (640, 512)
EOF
t vdu_graphics_sequences

cat >vdu_windows_and_origin.c <<'EOF'
#include "t.h"
int main() {
    bbc_clg();
    bbc_text_window(1, 20, 30, 2);
    bbc_graphics_window(0, 100, 1279, 900);
    bbc_graphics_origin(640, -1);
    bbc_reset_windows();
    bbc_bell();
    return 1;
}
EOF
cat >vdu_windows_and_origin.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vdu == [(16,), (28, 1, 20, 30, 2), (24, 0, 0, 100, 0, 0xFF, 4, 0x84, 3),
                     (29, 128, 2, 0xFF, 0xFF), (26,), (7,)], s.vdu
EOF
t vdu_windows_and_origin vdu

cat >vdu_chars_cursor_palette.c <<'EOF'
#include "t.h"
int main() {
    int i;
    i = 0;
    while (i < 8) {
        def[i] = 1 << i;
        i = i + 1;
    }
    bbc_define_char(224, &def[0]);
    bbc_cursor(0);
    bbc_palette(1, 4);
    bbc_cursor(1);
    return 1;
}
EOF
cat >vdu_chars_cursor_palette.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.chardefs[224] == [1, 2, 4, 8, 16, 32, 64, 128], s.chardefs
    assert s.vdu[1] == (23, 1, 0, 0, 0, 0, 0, 0, 0, 0), s.vdu
    assert s.palette[1] == 4 and s.vdu[2] == (19, 1, 4, 0, 0, 0)
    assert s.cursor_on
EOF
t vdu_chars_cursor_palette vdu

cat >vdu_mode_switches.c <<'EOF'
#include "t.h"
int main() {
    bbc_text_at_graphics(1);
    if ((bbc_vdu_status() & 32) == 0) return 2;
    bbc_text_at_graphics(0);
    if ((bbc_vdu_status() & 32) != 0) return 3;
    bbc_paged_mode(1);
    if ((bbc_vdu_status() & 4) == 0) return 4;
    bbc_paged_mode(0);
    bbc_printer(1);
    bbc_printer(0);
    bbc_vdu_enable(0);
    if ((bbc_vdu_status() & 128) == 0) return 5;
    bbc_vdu_enable(1);
    return 1;
}
EOF
cat >vdu_mode_switches.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [v[0] for v in s.vdu] == [5, 4, 14, 15, 2, 3, 21, 6], s.vdu
EOF
t vdu_mode_switches vdu sys

# --- Keyboard input ---

cat >osrdch_key_and_escape.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_getch() != 65) return 2;
    if (bbc_osrdch_error()) return 3;
    if (bbc_osrdch() != 27) return 4;
    if (!bbc_osrdch_error()) return 5;
    if (!bbc_escape_pending()) return 6;
    if (!bbc_acknowledge_escape()) return 7;
    if (bbc_escape_pending()) return 8;
    return 1;
}
EOF
cat >osrdch_key_and_escape.py <<'EOF'
def setup(s):
    s.keys = [65]
    orig = s.osrdch
    def osrdch():
        if not s.keys:
            s.escape = True
            s.sync_escape()
        orig()
    s.models[0xFFE0] = osrdch
EOF
t osrdch_key_and_escape

cat >inkey_key_timeout_escape.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_inkey(300) != 66) return 2;
    if (bbc_inkey(5) != BBC_INKEY_TIMEOUT) return 3;
    bbc_set_escape();
    if (bbc_inkey(0) != BBC_INKEY_ESCAPE) return 4;
    return 1;
}
EOF
cat >inkey_key_timeout_escape.py <<'EOF'
def setup(s):
    s.keys = [66]
def check(s, ret):
    assert ret == 1, ret
    assert (129, 44, 1) in s.osbytes and (129, 5, 0) in s.osbytes, s.osbytes
EOF
t inkey_key_timeout_escape sys

cat >key_pressed_and_scan.c <<'EOF'
#include "t.h"
int main() {
    if (!bbc_shift_pressed()) return 2;
    if (bbc_ctrl_pressed()) return 3;
    if (!bbc_key_pressed(-99)) return 4;
    if (bbc_key_scan(16) != 98) return 5;
    if (bbc_key_scan(99) != 255) return 6;
    return 1;
}
EOF
cat >key_pressed_and_scan.py <<'EOF'
def setup(s):
    s.keys_down = {0, 98}
def check(s, ret):
    assert ret == 1, ret
    assert (129, 0xFF, 0xFF) in s.osbytes and (129, 0x9D, 0xFF) in s.osbytes, s.osbytes
EOF
t key_pressed_and_scan sys

cat >readline_lines_and_escape.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_readline(&line[0], 20) != 5) return 2;
    if (!same(&line[0], "HELLO")) return 3;
    if (bbc_readline(&line[0], 3) != 3) return 4;
    if (!same(&line[0], "ABC")) return 5;
    bbc_set_escape();
    if (bbc_readline(&line[0], 20) != -1) return 6;
    if (line[0] != 0) return 7;
    return 1;
}
EOF
cat >readline_lines_and_escape.py <<'EOF'
def setup(s):
    s.lines = ["HELLO", "ABCDEF"]
EOF
t readline_lines_and_escape word

cat >keyboard_settings.c <<'EOF'
#include "t.h"
int main() {
    bbc_cursor_editing(1);
    bbc_set_key_repeat_delay(40);
    bbc_set_key_repeat_rate(5);
    bbc_flush_buffer(0);
    bbc_flush_buffer_class(1);
    return 1;
}
EOF
cat >keyboard_settings.py <<'EOF'
def setup(s):
    s.buffers[0] = [1, 2]
def check(s, ret):
    assert ret == 1, ret
    assert s.osbytes == [(4, 1, 0), (11, 40, 0), (12, 5, 0), (21, 0, 0), (15, 1, 0)], s.osbytes
    assert s.buffers[0] == [] and s.flushed == [("buffer", 0), ("class", 1)]
EOF
t keyboard_settings sys

# --- Escape handling: OSBYTE &7C/&7D set and clear the condition, &C8 disables the key ---

cat >escape_enable_uses_osbyte_200.c <<'EOF'
#include "t.h"
int main() {
    bbc_escape_enable(0);
    if (bbc_escape_pending()) return 2;
    bbc_escape_enable(1);
    return 1;
}
EOF
cat >escape_enable_uses_osbyte_200.py <<'EOF'
def setup(s):
    s.sysvars[200] = 2
def check(s, ret):
    assert ret == 1, ret
    assert s.osbytes == [(200, 1, 0xFE), (200, 0, 0xFE)], s.osbytes
    assert s.sysvars[200] == 2, s.sysvars
EOF
t escape_enable_uses_osbyte_200

cat >escape_disable_keeps_break_bit.c <<'EOF'
#include "t.h"
int main() {
    bbc_escape_enable(0);
    if (bbc_osbyte(200, 0, 255) != 3) return 2;
    return 1;
}
EOF
cat >escape_disable_keeps_break_bit.py <<'EOF'
def setup(s):
    s.sysvars[200] = 2
def check(s, ret):
    assert ret == 1, ret
    assert 124 not in [o[0] for o in s.osbytes] and 125 not in [o[0] for o in s.osbytes]
EOF
t escape_disable_keeps_break_bit

cat >escape_set_clear_acknowledge.c <<'EOF'
#include "t.h"
int main() {
    bbc_set_escape();
    if (!bbc_escape_pending()) return 2;
    bbc_clear_escape();
    if (bbc_escape_pending()) return 3;
    if (bbc_acknowledge_escape()) return 4;
    bbc_set_escape();
    if (!bbc_acknowledge_escape()) return 5;
    bbc_escape_as_ascii(1);
    return 1;
}
EOF
cat >escape_set_clear_acknowledge.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [o[0] for o in s.osbytes] == [125, 124, 126, 125, 126, 229], s.osbytes
    assert s.sysvars[229] == 1
EOF
t escape_set_clear_acknowledge

# --- OSBYTE ---

cat >osbyte_x_y_and_carry.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_osbyte(210, 1, 0) != 0) return 2;
    if (bbc_osbyte_y() != 9) return 3;
    if (bbc_osbyte(210, 0, 255) != 1) return 4;
    bbc_buffer_insert(0, 65);
    if (bbc_buffer_remove(0) != 65) return 5;
    if (bbc_osbyte_carry()) return 6;
    if (bbc_buffer_remove(0) != -1) return 7;
    if (!bbc_osbyte_carry()) return 8;
    return 1;
}
EOF
cat >osbyte_x_y_and_carry.py <<'EOF'
def setup(s):
    s.sysvars[211] = 9
EOF
t osbyte_x_y_and_carry sys

cat >system_reads.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_os_version() != 1) return 2;
    if (bbc_oshwm() != 0x1900) return 3;
    if (bbc_himem() != 0x7C00) return 4;
    if (bbc_mode_himem(0) != 0x3000) return 5;
    bbc_mode(4);
    if (bbc_screen_mode() != 4) return 6;
    if (bbc_himem() != 0x5800) return 7;
    return 1;
}
EOF
t system_reads sys

cat >text_cursor_reads.c <<'EOF'
#include "t.h"
int main() {
    bbc_gotoxy(10, 3);
    bbc_puts("XY");
    if (bbc_pos() != 12) return 2;
    if (bbc_vpos() != 3) return 3;
    bbc_gotoxy(11, 3);
    if (bbc_char_at_cursor() != 89) return 4;
    if (bbc_screen_mode() != 7) return 5;
    return 1;
}
EOF
t text_cursor_reads sys

cat >buffers_and_streams.c <<'EOF'
#include "t.h"
int main() {
    bbc_buffer_insert(0, 1);
    bbc_buffer_insert(0, 2);
    if (bbc_buffer_count(0) != 2) return 2;
    if (bbc_buffer_count(3) != 64) return 3;
    bbc_select_input(2);
    bbc_select_output(4);
    bbc_close_spool_exec();
    bbc_wait_vsync();
    return 1;
}
EOF
cat >buffers_and_streams.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert (128, 255, 0) in s.osbytes and (128, 252, 0) in s.osbytes, s.osbytes
    assert s.stream_in == 2 and s.stream_out == 4
    assert s.osbytes[-2:] == [(119, 0, 0), (19, 0, 0)], s.osbytes
EOF
t buffers_and_streams sys

cat >one_mhz_bus.c <<'EOF'
#include "t.h"
int main() {
    bbc_sheila_write(0x40, 0x7F);
    bbc_fred_write(1, 2);
    bbc_jim_write(3, 4);
    if (bbc_sheila_read(0x41) != 0x99) return 2;
    if (bbc_fred_read(1) != 2) return 3;
    if (bbc_jim_read(3) != 4) return 4;
    return 1;
}
EOF
cat >one_mhz_bus.py <<'EOF'
def setup(s):
    s.sheila[0x41] = 0x99
def check(s, ret):
    assert ret == 1, ret
    assert s.sheila[0x40] == 0x7F and s.fred[1] == 2 and s.jim[3] == 4
EOF
t one_mhz_bus sys

# --- ADVAL ---

cat >adval_channels_and_buttons.c <<'EOF'
#include "t.h"
int main() {
    bbc_adc_channels(4);
    bbc_adc_start(2);
    if (bbc_adval(1) != 0x7BCD) return 2;
    if (bbc_adval(4) != 0x1230) return 3;
    if (bbc_adval_buttons() != 2) return 4;
    if (bbc_adval_last_channel() != 3) return 5;
    return 1;
}
EOF
cat >adval_channels_and_buttons.py <<'EOF'
def setup(s):
    s.adc = [0, 0x7BCD, 0, 0, 0x1230]
    s.buttons = 0xFE
    s.last_channel = 3
def check(s, ret):
    assert ret == 1, ret
    assert s.osbytes[:2] == [(16, 4, 0), (17, 2, 0)], s.osbytes
EOF
t adval_channels_and_buttons sys

cat >adval_high_byte.c <<'EOF'
#include "t.h"
int main() {
    int v;
    v = bbc_adval(2);
    if ((v & 255) != 0x10) return 2;
    if (((v >> 8) & 255) != 0xFF) return 3;
    return 1;
}
EOF
cat >adval_high_byte.py <<'EOF'
def setup(s):
    s.adc = [0, 0, 0xFF10, 0, 0]
EOF
t adval_high_byte sys

# --- OSCLI ---

cat >oscli_commands.c <<'EOF'
#include "t.h"
int main() {
    bbc_oscli("CAT");
    bbc_oscli("FX 200,3");
    return 1;
}
EOF
cat >oscli_commands.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cli == ["CAT", "FX 200,3"], s.cli
EOF
t oscli_commands

cat >oscli_truncates.c <<'EOF'
#include "t.h"
char long_cmd[100];
int main() {
    int i;
    i = 0;
    while (i < 99) {
        long_cmd[i] = 65 + i % 26;
        i = i + 1;
    }
    long_cmd[99] = 0;
    bbc_oscli(&long_cmd[0]);
    return 1;
}
EOF
cat >oscli_truncates.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert len(s.cli[0]) == 79 and s.cli[0].startswith("ABC"), s.cli
EOF
t oscli_truncates

# --- OSWORD: clocks ---

cat >clock_read_write.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_time() != 0x3456789A) return 2;
    bbc_set_time(100000);
    if (bbc_time() != 100000) return 3;
    return 1;
}
EOF
cat >clock_read_write.py <<'EOF'
def setup(s):
    s.time = 0x123456789A
def check(s, ret):
    assert ret == 1, ret
    assert s.time == 100000
EOF
t clock_read_write word

cat >interval_timer_read_write.c <<'EOF'
#include "t.h"
int main() {
    bbc_set_interval_timer(-500);
    if (bbc_interval_timer() != -500) return 2;
    return 1;
}
EOF
cat >interval_timer_read_write.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.interval_timer == 0xFFFFFE0C, hex(s.interval_timer)
EOF
t interval_timer_read_write word

# --- OSWORD: memory, sound, graphics reads ---

cat >io_memory_read_write.c <<'EOF'
#include "t.h"
int main() {
    bbc_io_write(0x6000, 0x5A);
    if (bbc_io_read(0x6001) != 0xA5) return 2;
    if (bbc_io_read(0x6000) != 0x5A) return 3;
    return 1;
}
EOF
cat >io_memory_read_write.py <<'EOF'
def setup(s):
    s.mem[0x6001] = 0xA5
EOF
t io_memory_read_write word

cat >sound_and_envelope.c <<'EOF'
#include "t.h"
int main() {
    bbc_sound(1, -15, 200, 20);
    bbc_sound(-2, 3, 0, -1);
    bbc_envelope(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14);
    bbc_sound_enable(0);
    bbc_sound_enable(1);
    return 1;
}
EOF
cat >sound_and_envelope.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.sounds == [(1, -15, 200, 20), (-2, 3, 0, -1)], s.sounds
    assert s.envelopes == [tuple(range(1, 15))], s.envelopes
    assert s.osbytes == [(210, 1, 0), (210, 0, 0)], s.osbytes
EOF
t sound_and_envelope word sys

cat >point_on_and_off_screen.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_point(100, 200) != 3) return 2;
    if (bbc_point(101, 200) != 0) return 3;
    if (bbc_point(-1, 0) != 255) return 4;
    return 1;
}
EOF
cat >point_on_and_off_screen.py <<'EOF'
def setup(s):
    s.pixels[(100, 200)] = 3
EOF
t point_on_and_off_screen word

cat >char_def_round_trip.c <<'EOF'
#include "t.h"
int main() {
    def[0] = 0xFF;
    def[7] = 0x81;
    bbc_define_char(230, &def[0]);
    def[0] = 0;
    def[7] = 0;
    bbc_read_char_def(230, &def[0]);
    if (def[0] != 0xFF || def[7] != 0x81) return 2;
    bbc_read_char_def(65, &def[0]);
    if (def[0] != 66 || def[7] != 73) return 3;
    return 1;
}
EOF
t char_def_round_trip vdu word

cat >palette_read_write.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_read_palette(1) != 1) return 2;
    bbc_write_palette(1, 4);
    if (bbc_read_palette(1) != 4) return 3;
    return 1;
}
EOF
cat >palette_read_write.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.palette == {1: 4}, s.palette
EOF
t palette_read_write word

cat >graphics_cursor_read.c <<'EOF'
#include "t.h"
int main() {
    bbc_move(100, 200);
    bbc_draw(300, -40);
    bbc_read_graphics_cursor();
    if (bbc_graphics_previous_x() != 100) return 2;
    if (bbc_graphics_previous_y() != 200) return 3;
    if (bbc_graphics_cursor_x() != 300) return 4;
    if (bbc_graphics_cursor_y() != -40) return 5;
    return 1;
}
EOF
t graphics_cursor_read word

# --- File I/O ---

cat >osfind_bget_bput.c <<'EOF'
#include "t.h"
int main() {
    unsigned char h;
    h = bbc_osfind_open("DATA", BBC_OPEN_OUTPUT);
    if (h == 0) return 2;
    bbc_osbput(h, 10);
    bbc_osbput(h, 20);
    bbc_osfind_close(h);
    if (bbc_osfind_open("NONE", BBC_OPEN_INPUT) != 0) return 3;
    h = bbc_osfind_open("DATA", BBC_OPEN_INPUT);
    if (bbc_eof(h)) return 4;
    if (bbc_osbget(h) != 10 || bbc_osbget_eof()) return 5;
    if (bbc_osbget(h) != 20 || bbc_osbget_eof()) return 6;
    if (!bbc_eof(h)) return 7;
    bbc_osbget(h);
    if (!bbc_osbget_eof()) return 8;
    bbc_osfind_close(0);
    return 1;
}
EOF
cat >osfind_bget_bput.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.files["DATA"]["data"]) == bytes([10, 20]) and s.handles == {}
EOF
t osfind_bget_bput file

cat >osfile_load_uses_file_address.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_osfile_load("PROG") != 1) return 2;
    if (bbc_osfile_load_address() != 0x6000) return 3;
    if (bbc_osfile_length() != 3) return 4;
    return 1;
}
EOF
cat >osfile_load_uses_file_address.py <<'EOF'
def setup(s):
    s.files["PROG"] = {"load": 0x6000, "exec": 0x6001, "data": bytearray([7, 8, 9]), "attr": 0}
def check(s, ret):
    assert ret == 1, ret
    assert [s.mem[0x6000 + i] for i in range(3)] == [7, 8, 9]
EOF
t osfile_load_uses_file_address file

cat >osfile_load_two_files.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_osfile_load("A") != 1) return 2;
    if (bbc_osfile_load("B") != 1) return 3;
    if (bbc_io_read(0x6400) != 11 || bbc_io_read(0x6A00) != 22) return 4;
    return 1;
}
EOF
cat >osfile_load_two_files.py <<'EOF'
def setup(s):
    s.files["A"] = {"load": 0x6400, "exec": 0, "data": bytearray([11]), "attr": 0}
    s.files["B"] = {"load": 0x6A00, "exec": 0, "data": bytearray([22]), "attr": 0}
def check(s, ret):
    assert ret == 1, ret
    assert s.loads == [0x6400, 0x6A00], s.loads
EOF
t osfile_load_two_files file word

cat >osfile_load_at_address.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_osfile_load_at("PROG", 0x6800) != 1) return 2;
    if (bbc_osfile_exec_address() != 0x6001) return 3;
    return 1;
}
EOF
cat >osfile_load_at_address.py <<'EOF'
def setup(s):
    s.files["PROG"] = {"load": 0x6000, "exec": 0x6001, "data": bytearray([7, 8, 9]), "attr": 0}
def check(s, ret):
    assert ret == 1, ret
    assert [s.mem[0x6800 + i] for i in range(3)] == [7, 8, 9]
    assert s.mem[0x6000] == 0
EOF
t osfile_load_at_address file

cat >osfile_save_info_delete.c <<'EOF'
#include "t.h"
int main() {
    buf[0] = 1;
    buf[1] = 2;
    buf[2] = 3;
    if (bbc_osfile_save("OUT", (int)&buf[0], (int)&buf[3], 0x3000, 0x3010) != 1) return 2;
    if (bbc_osfile_info("OUT") != 1) return 3;
    if (bbc_osfile_load_address() != 0x3000) return 4;
    if (bbc_osfile_exec_address() != 0x3010) return 5;
    if (bbc_osfile_length() != 3) return 6;
    if (bbc_osfile_delete("OUT") != 1) return 7;
    if (bbc_osfile_info("OUT") != 0) return 8;
    return 1;
}
EOF
t osfile_save_info_delete file

cat >osfile_write_catalogue.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_osfile_set_load("F", 0x2000) != 1) return 2;
    if (bbc_osfile_set_exec("F", 0x2004) != 1) return 3;
    if (bbc_osfile_set_attributes("F", 8) != 1) return 4;
    bbc_osfile_info("F");
    if (bbc_osfile_attributes() != 8) return 5;
    if (bbc_osfile_write_info("F", 0x2100, 0x2200, 0) != 1) return 6;
    if (bbc_osfile_set_load("MISSING", 0) != 0) return 7;
    return 1;
}
EOF
cat >osfile_write_catalogue.py <<'EOF'
def setup(s):
    s.files["F"] = {"load": 0, "exec": 0, "data": bytearray(4), "attr": 0}
def check(s, ret):
    assert ret == 1, ret
    f = s.files["F"]
    assert (f["load"], f["exec"], f["attr"]) == (0x2100, 0x2200, 0), f
EOF
t osfile_write_catalogue file

cat >osargs_ptr_ext_flush.c <<'EOF'
#include "t.h"
int main() {
    unsigned char h;
    if (bbc_filing_system() != 4) return 2;
    h = bbc_osfind_open("TEN", BBC_OPEN_UPDATE);
    if (bbc_osargs_ext(h) != 10) return 3;
    if (bbc_osargs_ptr(h) != 0) return 4;
    bbc_osargs_set_ptr(h, 7);
    if (bbc_osbget(h) != 17) return 5;
    if (bbc_osargs_ptr(h) != 8) return 6;
    bbc_osargs_flush(h);
    bbc_osargs_flush(0);
    if (bbc_command_tail() != 0x0700) return 7;
    return 1;
}
EOF
cat >osargs_ptr_ext_flush.py <<'EOF'
def setup(s):
    s.files["TEN"] = {"load": 0, "exec": 0, "data": bytearray(range(10, 20)), "attr": 0}
    s.command_tail = 0x0700
def check(s, ret):
    assert ret == 1, ret
    assert s.flushed == [("osargs", 0x11), ("osargs", 0)], s.flushed
    assert s.mem[0x70] == 0 and s.mem[0x71] == 7
EOF
t osargs_ptr_ext_flush file args

cat >osgbpb_transfers.c <<'EOF'
#include "t.h"
int main() {
    unsigned char h;
    int i;
    i = 0;
    while (i < 8) {
        buf[i] = 100 + i;
        i = i + 1;
    }
    h = bbc_osfind_open("G", BBC_OPEN_OUTPUT);
    bbc_osgbpb_write(h, (int)&buf[0], 4);
    bbc_osgbpb_write_at(h, (int)&buf[4], 4, 10);
    bbc_osfind_close(h);
    h = bbc_osfind_open("G", BBC_OPEN_INPUT);
    if (bbc_osgbpb_read(h, (int)&buf[20], 4) != 0) return 2;
    if (buf[20] != 100 || buf[23] != 103) return 3;
    if (bbc_osgbpb_read_at(h, (int)&buf[30], 8, 10) != 4) return 4;
    if (buf[30] != 104 || buf[33] != 107) return 5;
    return 1;
}
EOF
cat >osgbpb_transfers.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.files["G"]["data"]) == bytes([100, 101, 102, 103, 0, 0, 0, 0, 0, 0, 104, 105, 106, 107])
EOF
t osgbpb_transfers file args

cat >osgbpb_title_dir_names.c <<'EOF'
#include "t.h"
int main() {
    if (bbc_osgbpb_title((int)&buf[0]) != 0) return 2;
    if (buf[0] != 4 || buf[1] != 68 || buf[5] != 3) return 3;
    bbc_osgbpb_dir((int)&buf[0]);
    if (buf[0] != 1 || buf[1] != 48 || buf[3] != 36) return 4;
    bbc_osgbpb_lib((int)&buf[0]);
    if (buf[3] != 36) return 5;
    if (bbc_osgbpb_names((int)&buf[0], 2, 0) != 0) return 6;
    if (bbc_osgbpb_next() != 2) return 7;
    if (buf[0] != 1 || buf[1] != 65 || buf[2] != 2 || buf[4] != 66) return 8;
    if (bbc_osgbpb_names((int)&buf[0], 2, bbc_osgbpb_next()) != 1) return 9;
    if (buf[1] != 67) return 10;
    return 1;
}
EOF
cat >osgbpb_title_dir_names.py <<'EOF'
def setup(s):
    s.title, s.boot = "DISC", 3
    for n in ("A", "BB", "C"):
        s.files[n] = {"load": 0, "exec": 0, "data": bytearray(), "attr": 0}
EOF
t osgbpb_title_dir_names args

# --- MOS entry points through the page-2 vectors ---

cat >vectored_entry_points.c <<'EOF'
#include "t.h"
int main() {
    bbc_puts("OK");
    bbc_osasci(13);
    bbc_newline();
    return 1;
}
EOF
cat >vectored_entry_points.py <<'EOF'
VECTORED = True
def check(s, ret):
    assert ret == 1, ret
    assert s.out == [79, 75, 10, 13, 10, 13], s.out
EOF
t vectored_entry_points

cat >vectored_detects_clobbered_vector.c <<'EOF'
#include "t.h"
int main() {
    asm {
        ldai 0
        sta 526  ; WRCHV low byte, $020E
    }
    bbc_oswrch(65);
    return 1;
}
EOF
cat >vectored_detects_clobbered_vector.py <<'EOF'
VECTORED = True
EXPECT_ERROR = "WRCHV at $020E was overwritten"
EOF
t vectored_detects_clobbered_vector

# Known bug (docs/known-bugs.md): rcc's 6502 frame storage starts at $0200,
# on MOS's page-2 vectors. These two reproduce it and fail once it is fixed.

cat >known_bug_frames_overwrite_irq1v.c <<'EOF'
#include "t.h"
int main() {
    bbc_cls();
    bbc_puts("HELLO, WORLD!");
    bbc_newline();
    return 1;
}
EOF
cat >known_bug_frames_overwrite_irq1v.py <<'EOF'
VECTORED = True
IRQ = 200
EXPECT_ERROR = "IRQ1V at $0204 was overwritten"
EOF
t known_bug_frames_overwrite_irq1v

cat >known_bug_frames_overwrite_wrchv.c <<'EOF'
#include "t.h"
int depth(int n, int a, int b, int c) {
    int x;
    int y;
    x = a + b;
    y = c + n;
    if (n == 0) {
        bbc_oswrch(65);
        return x + y;
    }
    return depth(n - 1, x, y, a);
}
int main() {
    depth(2, 1, 2, 3);
    return 1;
}
EOF
cat >known_bug_frames_overwrite_wrchv.py <<'EOF'
VECTORED = True
EXPECT_ERROR = "WRCHV at $020E was overwritten"
EOF
t known_bug_frames_overwrite_wrchv

echo "$pass passed"
exit $fail
