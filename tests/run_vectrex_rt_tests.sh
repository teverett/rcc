#!/usr/bin/env bash
# Tests src/rt/vectrex/ on tests/m6809_cpu.py through tests/vectrex_sim.py, whose BIOS stand-ins
# check each routine's entry conditions (DP, registers, BIOS RAM) against the commented BIOS
# disassembly and apply its documented effect. See vectrex_sim.py's header for what this does and
# does not verify.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the VectrexSim
# before the program starts, and an optional check(s, ret) run after it halts (by default ret
# must be 1). Every test starts with DP = $00, so each wrapper must set DP itself.
#
# Usage: tests/run_vectrex_rt_tests.sh [path/to/rcc]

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

LIB_DIR="$ROOT_DIR/src/rt/vectrex"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$LIB_DIR"/vectrex.h "$LIB_DIR"/vectrex.c .

fail=0
pass=0

if "$RCC" --target=6809-vectrex --format=coff --out=vectrex.o vectrex.c >vectrex.log 2>&1 \
    && [ ! -s vectrex.log ]; then
    echo "PASS vectrex_builds_without_warnings"
    pass=$((pass + 1))
else
    echo "FAIL vectrex_builds_without_warnings"
    sed 's/^/    /' vectrex.log
    fail=1
fi

cat >drive.py <<'PY'
import sys
sys.dont_write_bytecode = True
sys.path.insert(0, sys.argv[3])
from vectrex_sim import VectrexSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = VectrexSim(sys.argv[1])
s.cpu.dp = 0x00
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
assert s.bios_ram_writes == 0, "wrote $CBEB-$CBFF %d times" % s.bios_ram_writes
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME: builds NAME.c, links it as a Vectrex cartridge with vectrex.o, and runs NAME.py's
# snippet.
t() {
    local name="$1"
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=6809-vectrex --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=6809-vectrex --format=raw --out="$name.bin" "$name.o" vectrex.o >>"$name.log" 2>&1 \
        && python3 drive.py "$name.bin" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        sed 's/^/    /' "$name.log"
        fail=1
    fi
}

# --- Cartridge entry ---

cat >entry_uses_bios_default_stack.c <<'EOF'
int depth(int n) {
    if (n == 0) return 0;
    return depth(n - 1) + 1;
}
int main() {
    return depth(20) == 20;
}
EOF
cat >entry_uses_bios_default_stack.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    pc = s._entry()
    assert bytes(s.mem[pc:pc + 4]) == bytes([0x10, 0xCE, 0xCB, 0xEA]), s.mem[pc:pc + 4].hex()
EOF
t entry_uses_bios_default_stack

cat >entry_stack_stays_below_bios_ram.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_wait_recal();
    vectrex_print_str(0, 0, "STACK");
    return 1;
}
EOF
cat >entry_stack_stays_below_bios_ram.py <<'EOF'
def setup(s):
    s.mem[0xCBFE] = 0x73
    s.mem[0xCBFF] = 0x21
def check(s, ret):
    assert ret == 1, ret
    assert s.cpu.s <= 0xCBEA, hex(s.cpu.s)
    assert s.mem[0xCBFE] == 0x73 and s.mem[0xCBFF] == 0x21
EOF
t entry_stack_stays_below_bios_ram

# --- Frame, beam position, intensity ---

cat >wait_recal_counts_frames.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_wait_recal();
    vectrex_wait_recal();
    vectrex_wait_recal();
    return vectrex_frame_count() == 3;
}
EOF
cat >wait_recal_counts_frames.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert len(s.of("wait_recal")) == 3
    assert s.cpu.dp == 0xD0
EOF
t wait_recal_counts_frames

cat >reset0ref_recentres_beam.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_moveto(50, -40);
    vectrex_reset0ref();
    vectrex_dot(1, 2);
    return 1;
}
EOF
cat >reset0ref_recentres_beam.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("move") == [(50, -40, 0x7F)]
    assert s.of("reset0ref") == [()]
    assert s.of("dot") == [(1, 2, 5)]
EOF
t reset0ref_recentres_beam

cat >intensity_passes_level_in_a.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_intensity(0x7F);
    vectrex_intensity(0xFF);
    vectrex_intensity(0);
    return 1;
}
EOF
cat >intensity_passes_level_in_a.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("intensity") == [(0x7F,), (0xFF,), (0,)]
    assert s.mem[0xC827] == 0
EOF
t intensity_passes_level_in_a

cat >dot_is_relative_with_dwell.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_set_dot_dwell(20);
    vectrex_dot(10, -20);
    vectrex_dot(5, 5);
    vectrex_dot(-128, 127);
    return 1;
}
EOF
cat >dot_is_relative_with_dwell.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("dot") == [(10, -20, 20), (15, -15, 20), (-113, 112, 20)]
EOF
t dot_is_relative_with_dwell

cat >moveto_uses_scale.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_set_scale(0x40);
    vectrex_moveto(-3, 7);
    vectrex_set_scale(0xFF);
    vectrex_moveto(1, -1);
    return 1;
}
EOF
cat >moveto_uses_scale.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("move") == [(-3, 7, 0x40), (1, -1, 0xFF)]
    assert s.pen == (-2, 6)
EOF
t moveto_uses_scale

# --- Lines and vector lists ---

cat >draw_line_chains_from_beam.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_draw_line(10, -5);
    vectrex_draw_line(-20, 30);
    return 1;
}
EOF
cat >draw_line_chains_from_beam.py <<'EOF'
def setup(s):
    s.mem[0xC823] = 3
def check(s, ret):
    assert ret == 1, ret
    assert s.of("line") == [((0, 0), (10, -5), 0x7F), ((10, -5), (-10, 25), 0x7F)]
EOF
t draw_line_chains_from_beam

cat >draw_vlc_draws_count_plus_one.c <<'EOF'
#include "vectrex.h"
signed char box[7] = {2, 10, 0, 0, 10, -10, 0};
int main() {
    vectrex_draw_vlc(&box[0]);
    return 1;
}
EOF
cat >draw_vlc_draws_count_plus_one.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [l[:2] for l in s.of("line")] == [((0, 0), (0, 10)), ((0, 10), (10, 10)), ((10, 10), (10, 0))]
EOF
t draw_vlc_draws_count_plus_one

cat >moveto_draw_vlc_moves_first.c <<'EOF'
#include "vectrex.h"
signed char shape[7] = {2, 5, 5, 10, 0, 0, -10};
int main() {
    vectrex_moveto_draw_vlc(&shape[0]);
    return 1;
}
EOF
cat >moveto_draw_vlc_moves_first.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("move") == [(5, 5, 0x7F)]
    assert [l[:2] for l in s.of("line")] == [((5, 5), (5, 15)), ((5, 15), (-5, 15))]
EOF
t moveto_draw_vlc_moves_first

# --- Text ---

cat >print_str_passes_text_and_position.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_set_scale(0x20);
    vectrex_text_size(-6, 0x30);
    vectrex_print_str(-30, 40, "HELLO 42!");
    return 1;
}
EOF
cat >print_str_passes_text_and_position.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("text") == [(-30, 40, b"HELLO 42!", -6, 0x30)]
    assert s.mem[0xD004] == 0x7F
EOF
t print_str_passes_text_and_position

cat >print_str_truncates_and_keeps_frame.c <<'EOF'
#include "vectrex.h"
int show(int n, const char *s) {
    int k;
    k = n * 2;
    vectrex_print_str(0, 0, s);
    vectrex_print_str(1, -1, "");
    return k + n;
}
int main() {
    return show(7, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") == 21;
}
EOF
cat >print_str_truncates_and_keeps_frame.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("text") == [(0, 0, b"ABCDEFGHIJKLMNOPQRSTUVWXYZ012345", -8, 0x48), (1, -1, b"", -8, 0x48)]
EOF
t print_str_truncates_and_keeps_frame

# --- Buttons and joysticks ---

cat >read_buttons_returns_new_presses.c <<'EOF'
#include "vectrex.h"
int main() {
    if (vectrex_read_buttons() != 0x05) return 2;
    if (vectrex_read_buttons() != 0x02) return 3;
    if (vectrex_read_buttons() != 0x00) return 4;
    if (vectrex_buttons_held() != 0x07) return 5;
    return 1;
}
EOF
cat >read_buttons_returns_new_presses.py <<'EOF'
def setup(s):
    s.buttons = [0x05, 0x07, 0x07]
def check(s, ret):
    assert ret == 1, ret
    assert len(s.of("read_btns")) == 3
    assert s.mem[0xC810] == 0x07
EOF
t read_buttons_returns_new_presses

cat >read_buttons_bit_layout.c <<'EOF'
#include "vectrex.h"
int main() {
    unsigned char b;
    b = vectrex_read_buttons();
    if (b != (VECTREX_JOY2_BUTTON1 | VECTREX_JOY2_BUTTON4 | VECTREX_JOY1_BUTTON3)) return 2;
    if (vectrex_buttons_held() != b) return 3;
    return 1;
}
EOF
cat >read_buttons_bit_layout.py <<'EOF'
def setup(s):
    s.buttons = 0x94
def check(s, ret):
    assert ret == 1, ret
    assert [s.mem[0xC812 + i] for i in range(8)] == [0, 0, 0x04, 0, 0x10, 0, 0, 0x80]
EOF
t read_buttons_bit_layout

cat >joysticks_digital.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_read_joysticks();
    if (vectrex_joy1_x() != 64) return 2;
    if (vectrex_joy1_y() != -64) return 3;
    if (vectrex_joy2_x() != 0) return 4;
    if (vectrex_joy2_y() != 64) return 5;
    return 1;
}
EOF
cat >joysticks_digital.py <<'EOF'
def setup(s):
    s.joystick = {1: 100, 3: -100, 5: 10, 7: 127}
def check(s, ret):
    assert ret == 1, ret
    assert s.of("joy_digital") == [()]
EOF
t joysticks_digital

cat >joysticks_analog.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_read_joysticks_analog();
    if (vectrex_joy1_x() != 100) return 2;
    if (vectrex_joy1_y() != -100) return 3;
    if (vectrex_joy2_x() != 10) return 4;
    if (vectrex_joy2_y() != -128) return 5;
    return 1;
}
EOF
cat >joysticks_analog.py <<'EOF'
def setup(s):
    s.joystick = {1: 100, 3: -100, 5: 10, 7: -128}
def check(s, ret):
    assert ret == 1, ret
    assert s.of("joy_analog") == [()]
EOF
t joysticks_analog

# --- Sound ---

cat >sound_byte_writes_register.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_sound_byte(7, 0x3E);
    vectrex_sound_byte(8, 15);
    vectrex_sound_byte(0, 0xFE);
    return 1;
}
EOF
cat >sound_byte_writes_register.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("sound_byte") == [(7, 0x3E), (8, 15), (0, 0xFE)]
    assert s.mem[0xC807] == 0x3E and s.mem[0xC808] == 15 and s.mem[0xC800] == 0xFE
EOF
t sound_byte_writes_register

cat >sound_off_silences_and_stops_music.c <<'EOF'
#include "vectrex.h"
int main() {
    if (!vectrex_music_playing()) return 2;
    vectrex_sound_off();
    if (vectrex_music_playing()) return 3;
    return 1;
}
EOF
cat >sound_off_silences_and_stops_music.py <<'EOF'
def setup(s):
    s.mem[0xC856] = 0x80
    s.psg[8] = 15
def check(s, ret):
    assert ret == 1, ret
    assert s.of("clear_sound") == [()]
    assert s.psg == [0] * 15
EOF
t sound_off_silences_and_stops_music

cat >music_starts_and_runs_out.c <<'EOF'
#include "vectrex.h"
int play(int frames) {
    int n;
    n = 0;
    vectrex_music_start();
    while (n < frames) {
        vectrex_music_update(VECTREX_MUSIC_SCRAMBLE);
        vectrex_wait_recal();
        vectrex_do_sound();
        n = n + 1;
        if (!vectrex_music_playing()) return n;
    }
    return 0;
}
int main() {
    return play(10) == 4;
}
EOF
cat >music_starts_and_runs_out.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("music_start") == [(0xFDD3,)]
    assert len(s.of("music_continue")) == 3
    assert len(s.of("do_sound")) == 4
EOF
t music_starts_and_runs_out

cat >music_update_ignored_when_idle.c <<'EOF'
#include "vectrex.h"
int main() {
    int keep;
    keep = 1234;
    vectrex_music_update(VECTREX_MUSIC_POWER_ON);
    if (vectrex_music_playing()) return 2;
    vectrex_music_start();
    vectrex_music_update(VECTREX_MUSIC_POWER_ON);
    return keep == 1234;
}
EOF
cat >music_update_ignored_when_idle.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.of("music_start") == [(0xFD0D,)]
    assert s.cpu.dp == 0xD0
EOF
t music_update_ignored_when_idle

cat >do_sound_writes_changed_registers.c <<'EOF'
#include "vectrex.h"
int main() {
    vectrex_do_sound();
    return 1;
}
EOF
cat >do_sound_writes_changed_registers.py <<'EOF'
def setup(s):
    s.mem[0xC83F] = 0x09
    s.mem[0xC845] = 0x3E
    s.mem[0xC84C] = 0x77
def check(s, ret):
    assert ret == 1, ret
    assert s.psg[13] == 0x09 and s.psg[7] == 0x3E and s.psg[0] == 0x77
    assert s.mem[0xC80D] == 0x09 and s.mem[0xC800] == 0x77
EOF
t do_sound_writes_changed_registers

# --- Random numbers ---

cat >random_returns_a_register.c <<'EOF'
#include "vectrex.h"
int main() {
    if (vectrex_random() != 0x9C) return 2;
    if (vectrex_random() != 0x03) return 3;
    return 1;
}
EOF
cat >random_returns_a_register.py <<'EOF'
def setup(s):
    s.random_values = [0x9C, 0x03]
EOF
t random_returns_a_register

cat >random_values_combine.c <<'EOF'
#include "vectrex.h"
int main() {
    int sum;
    sum = vectrex_random();
    sum = sum + vectrex_random();
    sum = sum + vectrex_random();
    return sum;
}
EOF
cat >random_values_combine.py <<'EOF'
def setup(s):
    s.random_values = [0xFF, 0x80, 0x01]
def check(s, ret):
    assert ret == 0x180, ret
    assert len(s.of("random")) == 3
EOF
t random_values_combine

echo "$pass passed"
exit $fail
