#!/usr/bin/env bash
# Tests src/rt/atari5200/ (atari5200.c, atari5200_text.c) on py65's 6502 core through
# tests/atari5200_sim.py, which models the 5200 BIOS's start-up state and VBLANK handler plus
# GTIA/POKEY's controller registers, with the cartridge window read-only.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on the Atari5200Sim
# before the program starts, and an optional check(s, ret) run after it halts (by default ret
# must be 1).
#
# Usage: tests/run_atari5200_rt_tests.sh [path/to/rcc]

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

LIB_DIR="$ROOT_DIR/src/rt/atari5200"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$LIB_DIR"/*.h "$LIB_DIR"/*.c .

fail=0
pass=0

for lib in atari5200 atari5200_text; do
    if "$RCC" --target=5200 --format=coff --out="$lib.o" "$lib.c" >"$lib.log" 2>&1 \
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
from atari5200_sim import Atari5200Sim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = Atari5200Sim(sys.argv[1], vbi=ns.get("VBI", 2000))
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME: builds NAME.c, links it at $8000 with both library objects, and runs NAME.py's
# snippet.
t() {
    local name="$1"
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=5200 --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=5200 --format=raw --base='$8000' --out="$name.flat" \
            "$name.o" atari5200.o atari5200_text.o >>"$name.log" 2>&1 \
        && python3 drive.py "$name.flat" "$name.py" "$SCRIPT_DIR" >>"$name.log" 2>&1; then
        echo "PASS $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name"
        sed 's/^/    /' "$name.log"
        fail=1
    fi
}

# --- Colors go through the BIOS shadows, so the VBLANK handler keeps them ---

cat >setcolor_survives_vblank.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_setcolor(8, 0x3A);
    atari5200_waitvbl();
    atari5200_waitvbl();
    return 1;
}
EOF
cat >setcolor_survives_vblank.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.vbis >= 2, s.vbis
    assert s.mem[0x10] == 0x3A, hex(s.mem[0x10])
    assert s.color(8) == 0x3A, hex(s.color(8))
EOF
t setcolor_survives_vblank

cat >setcolor_every_index.c <<'EOF'
#include "atari5200.h"
int main() {
    unsigned char i;
    i = 0;
    while (i < 9) {
        atari5200_setcolor(i, 0x10 + i * 2);
        i = i + 1;
    }
    atari5200_waitvbl();
    return 1;
}
EOF
cat >setcolor_every_index.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    for i in range(9):
        assert s.mem[0x08 + i] == 0x10 + i * 2, (i, s.mem[0x08 + i])
        assert s.color(i) == 0x10 + i * 2, (i, s.color(i))
EOF
t setcolor_every_index

cat >setcolor_shows_immediately.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_setcolor(4, 0x46);
    return 1;
}
EOF
cat >setcolor_shows_immediately.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    assert s.vbis == 0
    assert s.gtia[0xC016] == 0x46, s.gtia
    assert s.mem[0x0C] == 0x46
EOF
t setcolor_shows_immediately

cat >setcolor_ignores_bad_index.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_setcolor(9, 0x55);
    atari5200_setcolor(200, 0x55);
    return 1;
}
EOF
cat >setcolor_ignores_bad_index.py <<'EOF'
VBI = 0
def setup(s):
    s.mem[0x11] = 0x77
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x11] == 0x77
    assert 0xC01B not in s.gtia, s.gtia
EOF
t setcolor_ignores_bad_index

# --- Pots: the VBLANK handler's PADDL shadows hold a whole scan; POKEY's POTs are mid-scan ---

cat >pot_reads_complete_scan.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_init();
    atari5200_waitvbl();
    atari5200_waitvbl();
    if (atari5200_pot(0) != 200) return 2;
    if (atari5200_pot(1) != 15) return 3;
    if (atari5200_pot(7) != 114) return 4;
    return 1;
}
EOF
cat >pot_reads_complete_scan.py <<'EOF'
def setup(s):
    s.pots = [200, 15, 228, 228, 228, 228, 228, 114]
EOF
t pot_reads_complete_scan

cat >pot_stable_within_frame.c <<'EOF'
#include "atari5200.h"
int main() {
    unsigned char a;
    unsigned char b;
    atari5200_init();
    atari5200_waitvbl();
    atari5200_waitvbl();
    a = atari5200_pot(2);
    atari5200_potgo();
    b = atari5200_pot(2);
    if (a != 180 || b != 180) return 2;
    return 1;
}
EOF
cat >pot_stable_within_frame.py <<'EOF'
def setup(s):
    s.pots[2] = 180
def check(s, ret):
    assert ret == 1, ret
    assert 0xE80B in s.pokey
EOF
t pot_stable_within_frame

# --- init/select: CONSOL keeps the pot lines on and picks the keypad's controller ---

cat >init_state.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_sound(2, 99, 0xA8);
    atari5200_init();
    return 1;
}
EOF
cat >init_state.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    for a in range(0xE800, 0xE809):
        assert s.pokey[a] == 0, (hex(a), s.pokey[a])
    assert s.gtia[0xC01F] == 4, s.gtia[0xC01F]
EOF
t init_state

cat >select_sets_consol.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_select(2);
    if (*(unsigned char *)0xC01F != 6) return 2;
    atari5200_select(7);
    if (*(unsigned char *)0xC01F != 7) return 3;
    atari5200_select(0);
    return 1;
}
EOF
cat >select_sets_consol.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    assert s.gtia[0xC01F] == 4
EOF
t select_sets_consol

# --- Keypad and top buttons, polled from POKEY ---

cat >keypad_every_key.c <<'EOF'
#include "atari5200.h"
int main() {
    unsigned char k;
    unsigned char *seen;
    seen = (unsigned char *)0x1000;
    atari5200_init();
    k = 0;
    while (k < 15) {
        *(unsigned char *)0x1100 = k;
        atari5200_waitvbl();
        seen[k] = atari5200_keypad();
        k = k + 1;
    }
    return 1;
}
EOF
cat >keypad_every_key.py <<'EOF'
VBI = 300
def setup(s):
    def on_vbi(orig=s.vblank):
        orig()
        s.press(0, s.mem[0x1100])
    s.vblank = on_vbi
def check(s, ret):
    assert ret == 1, ret
    assert [s.mem[0x1000 + k] for k in range(15)] == list(range(15)), [s.mem[0x1000 + k] for k in range(15)]
EOF
t keypad_every_key

cat >keypad_none.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_init();
    if (atari5200_keypad() != 5) return 2;
    *(unsigned char *)0x1100 = 1;
    atari5200_waitvbl();
    if (atari5200_keypad() != ATARI5200_KEY_NONE) return 3;
    return 1;
}
EOF
cat >keypad_none.py <<'EOF'
def setup(s):
    s.press(0, 5)
    def on_vbi(orig=s.vblank):
        orig()
        if s.mem[0x1100]:
            s.release(0)
    s.vblank = on_vbi
def check(s, ret):
    assert ret == 1, ret
    assert s.kbcode == 0x21 | (10 << 1), hex(s.kbcode)
EOF
t keypad_none

cat >keypad_selected_controller.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_init();
    if (atari5200_keypad() != ATARI5200_KEY_START) return 2;
    atari5200_select(3);
    atari5200_waitvbl();
    if (atari5200_keypad() != ATARI5200_KEY_HASH) return 3;
    atari5200_select(1);
    atari5200_waitvbl();
    if (atari5200_keypad() != ATARI5200_KEY_NONE) return 4;
    return 1;
}
EOF
cat >keypad_selected_controller.py <<'EOF'
def setup(s):
    s.press(0, 12)
    s.press(3, 11)
EOF
t keypad_selected_controller

cat >topbutton.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_init();
    if (atari5200_topbutton()) return 2;
    atari5200_select(2);
    atari5200_waitvbl();
    if (!atari5200_topbutton()) return 3;
    if (atari5200_keypad() != ATARI5200_KEY_NONE) return 4;
    return 1;
}
EOF
cat >topbutton.py <<'EOF'
def setup(s):
    s.top.add(2)
EOF
t topbutton

cat >trig.c <<'EOF'
#include "atari5200.h"
int main() {
    if (atari5200_trig(0)) return 2;
    if (!atari5200_trig(1)) return 3;
    if (!atari5200_trig(3)) return 4;
    return 1;
}
EOF
cat >trig.py <<'EOF'
def setup(s):
    s.trig = {1, 3}
EOF
t trig

# --- Frame timing and attract mode ---

cat >frames_and_waitvbl.c <<'EOF'
#include "atari5200.h"
int main() {
    unsigned char a;
    unsigned char b;
    a = atari5200_frames();
    atari5200_waitvbl();
    atari5200_waitvbl();
    atari5200_waitvbl();
    b = atari5200_frames();
    return b - a;
}
EOF
cat >frames_and_waitvbl.py <<'EOF'
def check(s, ret):
    assert ret == 3, ret
    assert s.vbis == 3, s.vbis
EOF
t frames_and_waitvbl

cat >frames_wraps.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_waitvbl();
    return atari5200_frames();
}
EOF
cat >frames_wraps.py <<'EOF'
def setup(s):
    s.mem[0x02] = 0xFF
def check(s, ret):
    assert ret == 0, ret
    assert s.mem[0x01] == 1
EOF
t frames_wraps

cat >noattract_restores_colors.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_setcolor(8, 0x3A);
    atari5200_waitvbl();
    if (*(unsigned char *)0x0004 != 0x80) return 2;
    atari5200_noattract();
    atari5200_waitvbl();
    return 1;
}
EOF
cat >noattract_restores_colors.py <<'EOF'
def setup(s):
    s.mem[0x04] = 0x90
    s.mem[0x01] = 0x55
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x04] == 0
    assert s.color(8) == 0x3A, hex(s.color(8))
EOF
t noattract_restores_colors

cat >attract_alters_colors.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_setcolor(8, 0x3A);
    atari5200_waitvbl();
    return 1;
}
EOF
cat >attract_alters_colors.py <<'EOF'
def setup(s):
    s.mem[0x04] = 0x90
    s.mem[0x01] = 0x55
def check(s, ret):
    assert ret == 1, ret
    assert s.color(8) == (0x3A ^ 0x55) & 0xF6, hex(s.color(8))
EOF
t attract_alters_colors

# --- Sound ---

cat >sound_channels.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_sound(0, 60, 0xAF);
    atari5200_sound(3, 121, 0xA4);
    return 1;
}
EOF
cat >sound_channels.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    assert (s.pokey[0xE800], s.pokey[0xE801]) == (60, 0xAF)
    assert (s.pokey[0xE806], s.pokey[0xE807]) == (121, 0xA4)
EOF
t sound_channels

cat >soundoff.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_sound(1, 60, 0xAF);
    atari5200_sound(2, 61, 0xAE);
    atari5200_soundoff();
    return 1;
}
EOF
cat >soundoff.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    for a in range(0xE800, 0xE808):
        assert s.pokey[a] == 0, hex(a)
EOF
t soundoff

# --- Text screen ---

cat >text_display_list.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_text();
    atari5200_waitvbl();
    return 1;
}
EOF
cat >text_display_list.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    dl = [s.mem[0x3FC0 + i] for i in range(32)]
    assert dl == [0x70, 0x70, 0x70, 0x42, 0x00, 0x3C] + [0x02] * 23 + [0x41, 0xC0, 0x3F], dl
    assert (s.mem[0x05], s.mem[0x06], s.mem[0x07]) == (0xC0, 0x3F, 0x22)
    assert (s.antic[0xD402], s.antic[0xD403], s.antic[0xD400]) == (0xC0, 0x3F, 0x22)
    assert s.mem[0x03] == 0
EOF
t text_display_list

cat >text_clears_screen.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_text();
    return 1;
}
EOF
cat >text_clears_screen.py <<'EOF'
VBI = 0
def setup(s):
    for a in range(0x3C00, 0x3FC0):
        s.mem[a] = 0x55
    s.mem[0x3FE0], s.mem[0x3FE1] = 7, 9
def check(s, ret):
    assert ret == 1, ret
    assert all(s.mem[a] == 0 for a in range(0x3C00, 0x3FC0))
    assert (s.mem[0x3FE0], s.mem[0x3FE1]) == (0, 0)
EOF
t text_clears_screen

cat >puts_codes.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_text();
    atari5200_puts("HI, 5200!");
    atari5200_putc(10);
    atari5200_puts("abc[_]");
    return 1;
}
EOF
cat >puts_codes.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    assert s.screen_row(0)[:10] == bytes([0x28, 0x29, 0x0C, 0x00, 0x15, 0x12, 0x10, 0x10, 0x01, 0x00]), s.screen_row(0)
    assert s.screen_row(1)[:7] == bytes([0x21, 0x22, 0x23, 0x3B, 0x3F, 0x3D, 0x00]), s.screen_row(1)
    assert (s.mem[0x3FE0], s.mem[0x3FE1]) == (6, 1)
EOF
t puts_codes

cat >putc_unprintable.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_text();
    atari5200_putc(65);
    atari5200_putc(9);
    atari5200_putc(126);
    atari5200_putc(96);
    atari5200_putc(66);
    return 1;
}
EOF
cat >putc_unprintable.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    assert s.screen_row(0)[:5] == bytes([0x21, 0, 0, 0, 0x22]), s.screen_row(0)
EOF
t putc_unprintable

cat >gotoxy.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_text();
    atari5200_gotoxy(39, 23);
    atari5200_putc(90);
    atari5200_gotoxy(5, 2);
    atari5200_gotoxy(40, 3);
    atari5200_gotoxy(3, 24);
    atari5200_putc(88);
    return 1;
}
EOF
cat >gotoxy.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    assert s.screen_row(22)[39] == 0x3A, s.screen_row(22)
    assert s.screen_row(2)[5] == 0x38, s.screen_row(2)
    assert s.screen_row(23) == bytes(40)
EOF
t gotoxy

cat >putc_wraps.c <<'EOF'
#include "atari5200.h"
int main() {
    unsigned char i;
    atari5200_text();
    i = 0;
    while (i < 41) {
        atari5200_putc(48 + i % 10);
        i = i + 1;
    }
    return 1;
}
EOF
cat >putc_wraps.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    assert s.screen_row(0) == bytes(0x10 + i % 10 for i in range(40)), s.screen_row(0)
    assert s.screen_row(1)[0] == 0x10
    assert (s.mem[0x3FE0], s.mem[0x3FE1]) == (1, 1)
EOF
t putc_wraps

cat >putc_scrolls.c <<'EOF'
#include "atari5200.h"
int main() {
    unsigned char i;
    atari5200_text();
    i = 0;
    while (i < 25) {
        atari5200_putc(65 + i);
        atari5200_putc(10);
        i = i + 1;
    }
    return 1;
}
EOF
cat >putc_scrolls.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    for row in range(23):
        assert s.screen_row(row)[0] == 0x21 + row + 2, (row, s.screen_row(row))
    assert s.screen_row(23) == bytes(40)
    assert (s.mem[0x3FE0], s.mem[0x3FE1]) == (0, 23)
EOF
t putc_scrolls

cat >cls_homes.c <<'EOF'
#include "atari5200.h"
int main() {
    atari5200_text();
    atari5200_gotoxy(10, 10);
    atari5200_puts("XYZ");
    atari5200_cls();
    atari5200_putc(81);
    return 1;
}
EOF
cat >cls_homes.py <<'EOF'
VBI = 0
def check(s, ret):
    assert ret == 1, ret
    assert s.screen_row(10) == bytes(40)
    assert s.screen_row(0)[0] == 0x31
EOF
t cls_homes

# --- Known bug: a writable global lands in the read-only cartridge (see docs/known-bugs.md's
# "`5200` globals are placed in the cartridge ROM" entry). Reported, not counted as a failure,
# while the bug reproduces.

cat >global_in_rom.c <<'EOF'
int counter;
int main() {
    counter = 5;
    return counter;
}
EOF
if "$RCC" --target=5200 --format=coff --out=global_in_rom.o global_in_rom.c >global_in_rom.log 2>&1 \
    && "$RCC" --link --target=5200 --format=raw --base='$8000' --out=global_in_rom.flat \
        global_in_rom.o >>global_in_rom.log 2>&1; then
    cat >global_in_rom.py <<'EOF'
VBI = 0
def check(s, ret):
    print("RET", ret)
EOF
    result="$(python3 drive.py global_in_rom.flat global_in_rom.py "$SCRIPT_DIR" 2>&1 | grep RET || true)"
    if [ "$result" = "RET 5" ]; then
        echo "PASS global_in_rom (known-bugs.md entry can be removed)"
    else
        echo "KNOWN global_in_rom: writable global reads back ${result#RET } instead of 5"
    fi
else
    echo "FAIL global_in_rom: build failed"
    sed 's/^/    /' global_in_rom.log
    fail=1
fi

echo "$pass passed"
exit $fail
