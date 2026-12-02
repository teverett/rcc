#!/usr/bin/env bash
# Tests src/rt/oric/ (oric.c, oric_hires.c, oric_via.c) on py65's 6502 core through
# tests/oric_sim.py, a model of the Oric's 6522 VIA and the AY-3-8912, keyboard, printer and
# cassette lines wired to it.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the OricSim before
# the program starts, and an optional check(s, ret) run after it halts (by default ret must be
# 1). A snippet that sets IRQ runs with the ROM keyboard-scan interrupt stand-in every IRQ
# instructions (see oric_sim.py).
#
# Usage: tests/run_oric_rt_tests.sh [path/to/rcc]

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
ORIC_DIR="$ROOT_DIR/src/rt/oric"
LIBS="oric oric_hires oric_via"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$ORIC_DIR"/*.h "$ORIC_DIR"/*.c .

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

for lib in $LIBS; do
    if "$RCC" --target=6502 --format=coff --out="$lib.o" "$lib.c" >"$lib.log" 2>&1 \
        && [ ! -s "$lib.log" ]; then
        ok "${lib}_builds_without_warnings"
    else
        bad "${lib}_builds_without_warnings" "$lib.log"
    fi
done

cat >drive.py <<'PY'
import sys
sys.path.insert(0, sys.argv[3])
from oric_sim import OricSim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = OricSim(sys.argv[1], irq=ns.get("IRQ", 0))
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME: builds NAME.c, links it at $0600 with every oric object, and runs NAME.py's snippet.
t() {
    local name="$1"
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=6502 --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=6502 --format=raw --base='$0600' --out="$name.flat" \
            "$name.o" oric.o oric_hires.o oric_via.o >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        ok "$name"
    else
        bad "$name" "$name.log"
    fi
}

# --- Text screen ---

cat >text_puts_and_attributes.c <<'EOF'
#include "oric.h"
int main() {
    oric_cls();
    oric_putc(2, 0, ORIC_INK_RED);
    oric_putc(2, 1, ORIC_PAPER_BLUE);
    oric_puts(2, 2, "OK");
    oric_putc(3, 5, 'A' | ORIC_INVERSE);
    return 1;
}
EOF
cat >text_puts_and_attributes.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    row2 = 0xBB80 + 2 * 40
    assert [s.mem[row2 + i] for i in range(5)] == [1, 20, 79, 75, 32]
    assert s.mem[0xBB80 + 3 * 40 + 5] == 0xC1
    assert s.mem[0xBB80] == 32 and s.mem[0xBFDF] == 32
EOF
t text_puts_and_attributes

cat >text_putchar_wraps_and_scrolls.c <<'EOF'
#include "oric.h"
int main() {
    oric_cls();
    oric_gotoxy(27, 38);
    oric_print("XYZ");
    return 1;
}
EOF
cat >text_putchar_wraps_and_scrolls.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0xBB80 + 26 * 40 + 38] == ord("X") and s.mem[0xBB80 + 26 * 40 + 39] == ord("Y")
    assert s.mem[0xBB80 + 27 * 40] == ord("Z")
EOF
t text_putchar_wraps_and_scrolls

# --- HIRES and character sets ---

cat >hires_switch_moves_charsets.c <<'EOF'
#include "oric.h"
int main() {
    oric_hires();
    return 1;
}
EOF
cat >hires_switch_moves_charsets.py <<'EOF'
def setup(s):
    for i in range(1920):
        s.mem[0xB400 + i] = (i * 7 + 3) & 0xFF
    for i in range(0xA000, 0xB400):
        s.mem[i] = 0x11
    s.mem[0xBB80 + 25 * 40] = ord("T")
def check(s, ret):
    assert ret == 1, ret
    assert all(s.mem[0x9800 + i] == (i * 7 + 3) & 0xFF for i in range(1920))
    assert all(s.mem[a] == 64 for a in range(0xA000, 0xBF40))
    assert s.mem[0xBFDF] == 30
    assert s.mem[0xBB80 + 25 * 40] == ord("T")
EOF
t hires_switch_moves_charsets

cat >hires_text_restores_charsets.c <<'EOF'
#include "oric.h"
unsigned char glyph[8];
int main() {
    int i;
    i = 0;
    while (i < 8) {
        glyph[i] = 63 - i;
        i = i + 1;
    }
    oric_hires();
    oric_define_char(0, 'A', &glyph[0]);
    oric_pixel(10, 10, 1);
    oric_text();
    return 1;
}
EOF
cat >hires_text_restores_charsets.py <<'EOF'
def setup(s):
    for i in range(1920):
        s.mem[0xB400 + i] = (i * 5) & 0xFF
def check(s, ret):
    assert ret == 1, ret
    assert [s.mem[0xB400 + 65 * 8 + i] for i in range(8)] == [63 - i for i in range(8)]
    assert all(s.mem[0xB400 + i] == (i * 5) & 0xFF for i in range(1920) if not 520 <= i < 528)
    assert all(s.mem[a] == 32 for a in range(0xBB80, 0xBFDF))
    assert s.mem[0xBFDF] == 26
EOF
t hires_text_restores_charsets

cat >hires_pixels.c <<'EOF'
#include "oric.h"
int main() {
    oric_hires();
    oric_pixel(0, 0, 1);
    oric_pixel(5, 0, 1);
    oric_pixel(6, 0, 1);
    oric_pixel(239, 199, 1);
    oric_pixel(5, 0, 0);
    if (oric_pixel_get(0, 0) != 1) return 2;
    if (oric_pixel_get(5, 0) != 0) return 3;
    if (oric_pixel_get(6, 0) != 1) return 4;
    if (oric_pixel_get(239, 199) != 1) return 5;
    if (oric_pixel_get(1, 0) != 0) return 6;
    return 1;
}
EOF
cat >hires_pixels.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0xA000] == 0x60 and s.mem[0xA001] == 0x60
    assert s.mem[0xA000 + 199 * 40 + 39] == 0x41
EOF
t hires_pixels

cat >hires_put_attribute.c <<'EOF'
#include "oric.h"
int main() {
    oric_hires();
    oric_hires_put(0, 50, ORIC_INK_GREEN);
    oric_hires_put(1, 50, 64 | 63);
    if (oric_pixel_get(0, 50) != 0) return 2;
    if (oric_pixel_get(6, 50) != 1) return 3;
    oric_hires_cls();
    if (oric_pixel_get(6, 50) != 0) return 4;
    return 1;
}
EOF
cat >hires_put_attribute.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0xA000 + 50 * 40] == 64 and s.mem[0xBFDF] == 30
EOF
t hires_put_attribute

cat >define_char_text_sets.c <<'EOF'
#include "oric.h"
unsigned char glyph[8];
int main() {
    int i;
    i = 0;
    while (i < 8) {
        glyph[i] = 1 << (i % 6);
        i = i + 1;
    }
    oric_define_char(0, 'B', &glyph[0]);
    oric_define_char(1, 33, &glyph[0]);
    return 1;
}
EOF
cat >define_char_text_sets.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    want = [1 << (i % 6) for i in range(8)]
    assert [s.mem[0xB400 + 66 * 8 + i] for i in range(8)] == want
    assert [s.mem[0xB800 + 33 * 8 + i] for i in range(8)] == want
    assert s.mem[0x9800 + 66 * 8] == 0
EOF
t define_char_text_sets

# --- AY-3-8912 sound ---

cat >ay_sound_registers.c <<'EOF'
#include "oric.h"
int main() {
    oric_sound_tone(1, 0x1234);
    oric_sound_noise(40);
    oric_sound_mixer(5, 2);
    oric_sound_volume(2, 12);
    oric_sound_volume(0, ORIC_AY_ENVELOPE);
    oric_sound_envelope(0xABCD, 9);
    return 1;
}
EOF
cat >ay_sound_registers.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.ay_log == [(2, 0x34), (3, 0x02), (6, 8), (7, 106), (10, 12), (8, 16),
                        (11, 0xCD), (12, 0xAB), (13, 9)], s.ay_log
    assert s.via[12] & 0x11 == 0x11 and s.via[12] & 0xEE == 0xCC, hex(s.via[12])
    assert s.via[3] == 0xFF
    assert not s.mpu.p & 0x04
EOF
t ay_sound_registers

cat >ay_read_back.c <<'EOF'
#include "oric.h"
int main() {
    oric_ay_write(ORIC_AY_ENV_LO, 0x5A);
    oric_ay_write(ORIC_AY_TONE_A_HI, 0xFF);
    if (oric_ay_read(ORIC_AY_ENV_LO) != 0x5A) return 2;
    if (oric_ay_read(ORIC_AY_TONE_A_HI) != 0x0F) return 3;
    return 1;
}
EOF
cat >ay_read_back.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.via[3] == 0xFF and s.via[12] & 0xEE == 0xCC
EOF
t ay_read_back

cat >ay_sound_off.c <<'EOF'
#include "oric.h"
int main() {
    oric_sound_volume(0, 15);
    oric_sound_volume(1, 15);
    oric_sound_mixer(7, 7);
    oric_sound_off();
    return 1;
}
EOF
cat >ay_sound_off.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.ay[8] == 0 and s.ay[9] == 0 and s.ay[10] == 0 and s.ay[7] == 127, s.ay
EOF
t ay_sound_off

cat >ay_writes_survive_interrupts.c <<'EOF'
#include "oric.h"
int main() {
    int i;
    i = 0;
    while (i < 40) {
        oric_sound_tone(0, 100 + i);
        oric_sound_volume(1, i & 15);
        i = i + 1;
    }
    if (oric_ay_read(0) != 139) return 2;
    return 1;
}
EOF
cat >ay_writes_survive_interrupts.py <<'EOF'
IRQ = 7
def check(s, ret):
    assert ret == 1, ret
    assert s.irqs > 50, s.irqs
    assert s.ay[0] == 139 and s.ay[1] == 0 and s.ay[9] == 39 & 15, s.ay
    assert all(reg in (0, 1, 9) for reg, _ in s.ay_log if reg != 14)
EOF
t ay_writes_survive_interrupts

# --- Keyboard ---

cat >key_down_single.c <<'EOF'
#include "oric.h"
int main() {
    if (oric_key_down(3, 5) != 1) return 2;
    if (oric_key_down(3, 4) != 0) return 3;
    if (oric_key_down(2, 5) != 0) return 4;
    if (oric_key_down(7, 0) != 1) return 5;
    return 1;
}
EOF
cat >key_down_single.py <<'EOF'
def setup(s):
    s.keys[3] = 0x20
    s.keys[7] = 0x01
def check(s, ret):
    assert ret == 1, ret
    assert not s.mpu.p & 0x04
EOF
t key_down_single

cat >key_row_mask.c <<'EOF'
#include "oric.h"
int main() {
    if (oric_key_row(6) != 0x81) return 2;
    if (oric_key_row(0) != 0) return 3;
    if (oric_key_row(1) != 0x3C) return 4;
    return 1;
}
EOF
cat >key_row_mask.py <<'EOF'
def setup(s):
    s.keys[6] = 0x81
    s.keys[1] = 0x3C
EOF
t key_row_mask

cat >key_any_none.c <<'EOF'
#include "oric.h"
int main() {
    return oric_key_any() + 1;
}
EOF
t key_any_none

cat >key_any_pressed.c <<'EOF'
#include "oric.h"
int main() {
    return oric_key_any();
}
EOF
cat >key_any_pressed.py <<'EOF'
def setup(s):
    s.keys[5] = 0x10
EOF
t key_any_pressed

cat >key_sets_port_output_keeps_mixer.c <<'EOF'
#include "oric.h"
int main() {
    return oric_key_down(4, 2);
}
EOF
cat >key_sets_port_output_keeps_mixer.py <<'EOF'
def setup(s):
    s.ay[7] = 0x3A
    s.keys[4] = 0x04
def check(s, ret):
    assert ret == 1, ret
    assert s.ay[7] == 0x7A, hex(s.ay[7])
EOF
t key_sets_port_output_keeps_mixer

cat >key_scan_survives_interrupts.c <<'EOF'
#include "oric.h"
int main() {
    int n;
    n = 0;
    while (n < 20) {
        if (oric_key_row(2) != 0x42) return 2;
        if (oric_key_down(5, 1) != 0) return 3;
        n = n + 1;
    }
    return 1;
}
EOF
cat >key_scan_survives_interrupts.py <<'EOF'
IRQ = 5
def setup(s):
    s.keys[2] = 0x42
def check(s, ret):
    assert ret == 1, ret
    assert s.irqs > 100, s.irqs
EOF
t key_scan_survives_interrupts

# --- Printer ---

cat >lprint_acknowledged.c <<'EOF'
#include "oric.h"
int main() {
    if (oric_lprint('H') != 1) return 2;
    if (oric_lprint('I') != 1) return 3;
    return 1;
}
EOF
cat >lprint_acknowledged.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.printed == [72, 73], s.printed
    assert s.via[0] & 0x10 and not s.via[13] & 0x02
EOF
t lprint_acknowledged

cat >lprint_times_out.c <<'EOF'
#include "oric.h"
int main() {
    return oric_lprint(27) + 1;
}
EOF
cat >lprint_times_out.py <<'EOF'
def setup(s):
    s.printer_ack = False
def check(s, ret):
    assert ret == 1, ret
    assert s.printed == [27], s.printed
    assert not s.mpu.p & 0x04
EOF
t lprint_times_out

# --- Cassette ---

cat >tape_motor_and_output.c <<'EOF'
#include "oric.h"
int main() {
    oric_tape_motor(1);
    oric_tape_out(1);
    oric_tape_out(0);
    oric_tape_motor(0);
    return 1;
}
EOF
cat >tape_motor_and_output.py <<'EOF'
def setup(s):
    s.via[2] = 0x37
def check(s, ret):
    assert ret == 1, ret
    assert s.relay_log == [1, 0], s.relay_log
    assert s.tape_out_log == [1, 0], s.tape_out_log
    assert s.via[2] == 0xF7, hex(s.via[2])
EOF
t tape_motor_and_output

cat >tape_input_edge.c <<'EOF'
#include "oric.h"
int main() {
    if (oric_tape_in_edge() != 1) return 2;
    if (oric_tape_in_edge() != 0) return 3;
    return 1;
}
EOF
cat >tape_input_edge.py <<'EOF'
def setup(s):
    s.via[13] = 0x12
def check(s, ret):
    assert ret == 1, ret
    assert s.via[13] == 0x02, hex(s.via[13])
EOF
t tape_input_edge

echo "$pass passed"
if [ "$fail" -ne 0 ]; then
    echo "FAILURES"
    exit 1
fi
