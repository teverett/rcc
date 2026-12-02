#!/usr/bin/env bash
# Runs src/rt/trs80/trs80.c's public functions on a Z80 core (`z80-python`).
# trs80.c makes no ROM/DOS call, so the simulator's memory array is the screen
# and the keyboard matrix, and OUTs to port $FF go to a port-write callback.
#
# Usage: tests/run_trs80_rt_tests.sh [path/to/rcc]

set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
RCC="$ROOT_DIR/build/bin/rcc"
for arg in "$@"; do
    case "$arg" in
        *) RCC="$arg" ;;
    esac
done
# Resolved to an absolute path because the script changes directory below.
RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! python3 -c "import z80_python" >/dev/null 2>&1; then
    echo "z80-python not found - install it (e.g. 'pip install z80-python')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"

fail=0

run_z80() {
    # $1 = .flat path, writes final memory image (16384 bytes, as hex) to stdout
    python3 - "$1" <<'PY'
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()

base = 0x8000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data

cpu = Z80CPU(memory.__getitem__, memory.__setitem__)
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:  # "halt: jp halt"
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")

sys.stdout.write(memory[0x3C00:0x4000].hex())
PY
}

# trs80_cls() fills the whole 64x16 (1024-byte) screen with spaces, and
# nothing else - every byte of video RAM should read back as 0x20.
cat >cls_main.c <<'EOF'
#include "trs80.h"
int main() {
    trs80_cls();
    return 0;
}
EOF
cp "$ROOT_DIR/src/rt/trs80/trs80.h" "$ROOT_DIR/src/rt/trs80/trs80.c" .
"$RCC" --target=z80 --format=coff cls_main.c >/dev/null
"$RCC" --target=z80 --format=coff trs80.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=cls.flat build/cls_main.o build/trs80.o

mem_hex="$(run_z80 "$PWD/cls.flat")" || { echo "FAIL trs80_cls: $mem_hex"; fail=1; }
expected_hex="$(python3 -c 'print(("20" * 1024))')"
if [ "$mem_hex" = "$expected_hex" ]; then
    echo "PASS trs80_cls_fills_screen_with_spaces"
else
    echo "FAIL trs80_cls_fills_screen_with_spaces: video RAM isn't all spaces"
    fail=1
fi

# trs80_puts(row, col, s) writes s's own bytes starting at row*64+col,
# left to right, leaving every other cell as trs80_cls() left it.
cat >puts_main.c <<'EOF'
#include "trs80.h"
int main() {
    trs80_cls();
    trs80_puts(2, 10, "HI!");
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff puts_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=puts.flat build/puts_main.o build/trs80.o

mem_hex="$(run_z80 "$PWD/puts.flat")" || { echo "FAIL trs80_puts: $mem_hex"; fail=1; }
python3 - "$mem_hex" <<'PY' || fail=1
import sys
mem = bytes.fromhex(sys.argv[1])
start = 2 * 64 + 10
assert mem[start:start + 3] == b"HI!", f"expected b'HI!' at offset {start}, got {mem[start:start + 3]!r}"
rest = mem[:start] + mem[start + 3:]
assert rest == b" " * len(rest), "trs80_puts touched a cell outside its own 3-character span"
print("PASS trs80_puts_writes_string_at_row_col")
PY

# trs80_putchar(c)/trs80_print(s) track their own cursor, wrapping to column 0
# of the next row (never touching row 0 - a 64-character string stays on one
# row, exactly filling it) once the cursor would otherwise run past column 63.
cat >print_main.c <<'EOF'
#include "trs80.h"
int main() {
    trs80_cls();
    trs80_print("ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKL");
    trs80_putchar('!');
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff print_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=print.flat build/print_main.o build/trs80.o

mem_hex="$(run_z80 "$PWD/print.flat")" || { echo "FAIL trs80_print: $mem_hex"; fail=1; }
python3 - "$mem_hex" <<'PY' || fail=1
import sys
mem = bytes.fromhex(sys.argv[1])
row0 = mem[0:64]
row1 = mem[64:128]
assert row0 == b"ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKL", row0
assert row1[0:1] == b"!", f"expected the 65th character to wrap to row 1 column 0, got {row1[0:1]!r}"
assert row1[1:] == b" " * 63, "trs80_putchar's wrap touched more of row 1 than just column 0"
print("PASS trs80_print_wraps_at_column_63")
PY

# trs80_scroll() shifts every row up by one (row 0's own contents are lost)
# and clears the newly-exposed bottom row, without moving any other row's
# own contents sideways.
cat >scroll_main.c <<'EOF'
#include "trs80.h"
int main() {
    trs80_cls();
    trs80_putc(0, 0, 'X');
    trs80_putc(1, 0, 'Y');
    trs80_putc(15, 63, 'Z');
    trs80_scroll();
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff scroll_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=scroll.flat build/scroll_main.o build/trs80.o

mem_hex="$(run_z80 "$PWD/scroll.flat")" || { echo "FAIL trs80_scroll: $mem_hex"; fail=1; }
python3 - "$mem_hex" <<'PY' || fail=1
import sys
mem = bytes.fromhex(sys.argv[1])
assert mem[0:1] == b"Y", f"row 0 should now hold what was row 1 ('Y'), got {mem[0:1]!r}"
assert mem[64:65] == b" ", "row 1 should now hold what was row 2 (blank)"
assert mem[15 * 64:16 * 64] == b" " * 64, "the newly-exposed bottom row should be all spaces"
print("PASS trs80_scroll_shifts_rows_up_and_clears_bottom_row")
PY

# trs80_key_row(row) reads the keyboard matrix row at TRS80_KEYBOARD_BASE |
# (1 << row) with no decoding - whatever bits are set there come back
# unchanged.
cat >key_row_main.c <<'EOF'
#include "trs80.h"
int main() {
    return trs80_key_row(2);
}
EOF
"$RCC" --target=z80 --format=coff key_row_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=key_row.flat build/key_row_main.o build/trs80.o

python3 - "$PWD/key_row.flat" <<'PY' || fail=1
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()

base = 0x8000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data
memory[0x3800 | (1 << 2)] = 0x5A  # row 2's own address; an arbitrary column mask

cpu = Z80CPU(memory.__getitem__, memory.__setitem__)
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")

val = (cpu.h << 8) | cpu.l
assert val == 0x5A, f"expected trs80_key_row(2) == 0x5A, got {val:#x}"
print("PASS trs80_key_row_reads_matrix_address")
PY

# trs80_any_key_down() ORs all 8 rows together, so it's 0 when nothing is
# held down anywhere and 1 as soon as any one row has any bit set.
cat >any_key_main.c <<'EOF'
#include "trs80.h"
int main() {
    return trs80_any_key_down();
}
EOF
"$RCC" --target=z80 --format=coff any_key_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=any_key.flat build/any_key_main.o build/trs80.o

python3 - "$PWD/any_key.flat" <<'PY' || fail=1
import sys
from z80_python import Z80CPU

def run(poke_addr, poke_val):
    with open(sys.argv[1], "rb") as f:
        data = f.read()
    base = 0x8000
    memory = bytearray(0x10000)
    memory[base:base + len(data)] = data
    if poke_addr is not None:
        memory[poke_addr] = poke_val
    cpu = Z80CPU(memory.__getitem__, memory.__setitem__)
    cpu.pc = base
    for _ in range(2_000_000):
        pc_before = cpu.pc
        cpu.step()
        if cpu.pc == pc_before:
            return cpu.l
    sys.exit("simulator never reached the halt loop (step limit exceeded)")

assert run(None, 0) == 0, "expected trs80_any_key_down() == 0 with no keys held"
assert run(0x3800 | (1 << 5), 0x01) == 1, "expected trs80_any_key_down() == 1 with row 5 held"
print("PASS trs80_any_key_down_detects_any_row")
PY

# Runs a program with keyboard matrix bytes poked in first and returns L.
cat >run_keys.py <<'PY'
import sys
from z80_python import Z80CPU

def run(path, pokes):
    with open(path, "rb") as f:
        data = f.read()
    base = 0x8000
    memory = bytearray(0x10000)
    memory[base:base + len(data)] = data
    for addr, val in pokes.items():
        memory[addr] = val
    cpu = Z80CPU(memory.__getitem__, memory.__setitem__)
    cpu.pc = base
    for _ in range(2_000_000):
        pc_before = cpu.pc
        cpu.step()
        if cpu.pc == pc_before:
            return cpu.l
    sys.exit("simulator never reached the halt loop (step limit exceeded)")

def row(r):
    return 0x3800 | (1 << r)
PY

# trs80_key_ascii() decodes the lower keycap legend with no SHIFT held, and
# picks the lowest row/column when several keys are held.
cat >key_ascii_main.c <<'EOF'
#include "trs80.h"
int main() {
    return trs80_key_ascii();
}
EOF
"$RCC" --target=z80 --format=coff key_ascii_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=key_ascii.flat build/key_ascii_main.o build/trs80.o

python3 - "$PWD/key_ascii.flat" <<'PY' || fail=1
import sys
sys.path.insert(0, ".")
from run_keys import run, row
f = sys.argv[1]
assert run(f, {}) == 0, "no key held should return 0"
assert run(f, {row(0): 0x02}) == ord("A"), "row 0 bit 1 is A"
assert run(f, {row(3): 0x04}) == ord("Z"), "row 3 bit 2 is Z"
assert run(f, {row(4): 0x80}) == ord("7"), "row 4 bit 7 is 7"
assert run(f, {row(5): 0x04}) == ord(":"), "row 5 bit 2 is :"
assert run(f, {row(5): 0x80}) == ord("/"), "row 5 bit 7 is /"
assert run(f, {row(6): 0x01}) == 13, "ENTER is 13"
assert run(f, {row(6): 0x02}) == 31, "CLEAR is 31"
assert run(f, {row(6): 0x04}) == 1, "BREAK is 1"
assert run(f, {row(6): 0x08}) == 91, "UP is 91"
assert run(f, {row(6): 0x10}) == 10, "DOWN is 10"
assert run(f, {row(6): 0x20}) == 8, "LEFT is 8"
assert run(f, {row(6): 0x40}) == 9, "RIGHT is 9"
assert run(f, {row(6): 0x80}) == 32, "SPACE is 32"
assert run(f, {row(1): 0x01, row(2): 0x01}) == ord("H"), "lowest row wins"
assert run(f, {row(3): 0xF8}) == 0, "row 3 bits 3-7 have no key"
print("PASS trs80_key_ascii_unshifted")
PY

# With SHIFT held (row 7 bit 0 on both models, or the Model III right SHIFT on
# bit 1), the upper keycap legend comes back; letters, @ and 0 don't change.
python3 - "$PWD/key_ascii.flat" <<'PY' || fail=1
import sys
sys.path.insert(0, ".")
from run_keys import run, row
f = sys.argv[1]
for shift in (0x01, 0x02):
    def k(r, bits):
        return run(f, {row(7): shift, row(r): bits})
    assert k(4, 0x02) == ord("!"), "SHIFT+1 is !"
    assert k(4, 0x04) == ord('"'), 'SHIFT+2 is "'
    assert k(4, 0x80) == ord("'"), "SHIFT+7 is '"
    assert k(5, 0x01) == ord("("), "SHIFT+8 is ("
    assert k(5, 0x04) == ord("*"), "SHIFT+: is *"
    assert k(5, 0x08) == ord("+"), "SHIFT+; is +"
    assert k(5, 0x10) == ord("<"), "SHIFT+, is <"
    assert k(5, 0x20) == ord("="), "SHIFT+- is ="
    assert k(5, 0x80) == ord("?"), "SHIFT+/ is ?"
    assert k(4, 0x01) == ord("0"), "SHIFT+0 is 0"
    assert k(0, 0x01) == ord("@"), "SHIFT+@ is @"
    assert k(1, 0x80) == ord("O"), "SHIFT+O is O"
    assert k(6, 0x01) == 13, "SHIFT+ENTER is 13"
    assert run(f, {row(7): shift}) == 0, "SHIFT alone is not a key"
assert run(f, {row(7): 0x04, row(4): 0x02}) == ord("1"), "row 7 bit 2 is not SHIFT"
print("PASS trs80_key_ascii_shifted")
PY

# trs80_shift_down() reports either SHIFT bit of row 7 and nothing else.
cat >shift_main.c <<'EOF'
#include "trs80.h"
int main() {
    return trs80_shift_down();
}
EOF
"$RCC" --target=z80 --format=coff shift_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=shift.flat build/shift_main.o build/trs80.o

python3 - "$PWD/shift.flat" <<'PY' || fail=1
import sys
sys.path.insert(0, ".")
from run_keys import run, row
f = sys.argv[1]
assert run(f, {}) == 0
assert run(f, {row(7): 0x01}) == 1, "left SHIFT, or either SHIFT on a Model I"
assert run(f, {row(7): 0x02}) == 1, "Model III right SHIFT"
assert run(f, {row(7): 0xFC}) == 0, "row 7 bits 2-7 are not SHIFT"
assert run(f, {row(6): 0xFF}) == 0, "other rows are not SHIFT"
print("PASS trs80_shift_down")
PY

# trs80_wait_key() returns the held key's code; with the key held from the
# start it returns at once.
cat >wait_key_main.c <<'EOF'
#include "trs80.h"
int main() {
    return trs80_wait_key();
}
EOF
"$RCC" --target=z80 --format=coff wait_key_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=wait_key.flat build/wait_key_main.o build/trs80.o

python3 - "$PWD/wait_key.flat" <<'PY' || fail=1
import sys
sys.path.insert(0, ".")
from run_keys import run, row
f = sys.argv[1]
assert run(f, {row(2): 0x10}) == ord("T")
assert run(f, {row(7): 0x01, row(5): 0x40}) == ord(">")
print("PASS trs80_wait_key_returns_held_key")
PY

# trs80_wait_key() keeps polling until a key appears: a memory-read hook only
# reports SPACE held after the program has read the matrix 200 times.
python3 - "$PWD/wait_key.flat" <<'PY' || fail=1
import sys
from z80_python import Z80CPU
with open(sys.argv[1], "rb") as f:
    data = f.read()
base = 0x8000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data
reads = [0]
def rd(addr):
    if 0x3800 <= addr <= 0x38FF:
        reads[0] += 1
        if reads[0] > 200 and addr == 0x3800 | (1 << 6):
            return 0x80
    return memory[addr]
cpu = Z80CPU(rd, memory.__setitem__)
cpu.pc = base
for _ in range(5_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")
assert reads[0] > 200, f"only {reads[0]} matrix reads"
assert cpu.l == 32, f"expected SPACE (32), got {cpu.l}"
print("PASS trs80_wait_key_polls_until_pressed")
PY

# trs80_set_pixel()/trs80_reset_pixel() place pixel (x, y) in cell
# (y / 3) * 64 + x / 2 at bit (y % 3) * 2 + (x & 1), turning a text cell into a
# graphics cell (bit 7 set, bit 6 clear).
cat >pixel_main.c <<'EOF'
#include "trs80.h"
int main() {
    trs80_cls();
    trs80_set_pixel(0, 0);
    trs80_set_pixel(1, 0);
    trs80_set_pixel(0, 1);
    trs80_set_pixel(1, 2);
    trs80_set_pixel(127, 47);
    trs80_set_pixel(5, 4);
    trs80_reset_pixel(1, 0);
    trs80_putc(5, 5, 65);
    trs80_reset_pixel(10, 16);
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff pixel_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=pixel.flat build/pixel_main.o build/trs80.o

mem_hex="$(run_z80 "$PWD/pixel.flat")" || { echo "FAIL trs80_set_pixel: $mem_hex"; fail=1; }
python3 - "$mem_hex" <<'PY' || fail=1
import sys
mem = bytes.fromhex(sys.argv[1])
assert mem[0] == 0x80 | 0x01 | 0x04 | 0x20, f"cell 0 = {mem[0]:#x}"
assert mem[1023] == 0x80 | 0x20, f"cell 1023 = {mem[1023]:#x}"
assert mem[64 + 2] == 0x80 | 0x08, f"cell (1, 2) = {mem[66]:#x}"
assert mem[5 * 64 + 5] == 0x80, f"reset on a text cell should leave an empty graphics cell, got {mem[325]:#x}"
others = [i for i in range(1024) if i not in (0, 1023, 66, 325) and mem[i] != 0x20]
assert not others, f"unexpected cells touched: {others}"
print("PASS trs80_set_reset_pixel")
PY

# trs80_point() reads back a lit pixel as 1, a dark one as 0, and any pixel of
# a text cell as 0.
cat >point_main.c <<'EOF'
#include "trs80.h"
int main() {
    int r;
    trs80_cls();
    trs80_set_pixel(7, 5);
    trs80_putc(0, 0, 191);
    r = 0;
    if (trs80_point(7, 5)) r = r | 1;
    if (trs80_point(6, 5)) r = r | 2;
    if (trs80_point(7, 4)) r = r | 4;
    if (trs80_point(0, 0)) r = r | 16;
    trs80_putc(1, 3, 65);
    if (trs80_point(7, 5)) r = r | 8;
    trs80_reset_pixel(1, 2);
    if (trs80_point(1, 2)) r = r | 32;
    if (trs80_point(0, 2)) r = r | 64;
    return r;
}
EOF
"$RCC" --target=z80 --format=coff point_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=point.flat build/point_main.o build/trs80.o

python3 - "$PWD/point.flat" <<'PY' || fail=1
import sys
sys.path.insert(0, ".")
from run_keys import run
r = run(sys.argv[1], {})
assert r == 1 | 16 | 64, f"expected {1 | 16 | 64:#x}, got {r:#x}"
print("PASS trs80_point_reads_pixels")
PY

# trs80_cassette_out(level) writes level & 3 to port $FF.
cat >cass_main.c <<'EOF'
#include "trs80.h"
int main() {
    trs80_cassette_out(1);
    trs80_cassette_out(2);
    trs80_cassette_out(0);
    trs80_cassette_out(255);
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff cass_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=cass.flat build/cass_main.o build/trs80.o

python3 - "$PWD/cass.flat" <<'PY' || fail=1
import sys
from z80_python import Z80CPU
with open(sys.argv[1], "rb") as f:
    data = f.read()
base = 0x8000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data
writes = []
cpu = Z80CPU(memory.__getitem__, memory.__setitem__,
             read_port=lambda port: 0xFF,
             write_port=lambda port, val: writes.append((port & 0xFF, val)))
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")
assert writes == [(0xFF, 1), (0xFF, 2), (0xFF, 0), (0xFF, 3)], writes
print("PASS trs80_cassette_out_writes_port_ff")
PY

# trs80_cassette_out() toggling bit 0 produces a square wave: every write to
# port $FF alternates between 1 and 0, with nothing else written.
cat >tone_main.c <<'EOF'
#include "trs80.h"
int main() {
    int i;
    i = 0;
    while (i < 8) {
        trs80_cassette_out(1);
        trs80_cassette_out(0);
        i = i + 1;
    }
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff tone_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=tone.flat build/tone_main.o build/trs80.o

python3 - "$PWD/tone.flat" <<'PY' || fail=1
import sys
from z80_python import Z80CPU
with open(sys.argv[1], "rb") as f:
    data = f.read()
base = 0x8000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data
writes = []
cpu = Z80CPU(memory.__getitem__, memory.__setitem__,
             read_port=lambda port: 0xFF,
             write_port=lambda port, val: writes.append((port & 0xFF, val)))
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")
assert writes == [(0xFF, 1), (0xFF, 0)] * 8, writes
print("PASS trs80_cassette_out_square_wave")
PY

# --format=cmd (CmdFormat.cpp) wraps the exact same linked program --format=raw
# produces, just split into TYPE/LENGTH/DATA records (see
# ../src/fileformat/cmd/CmdFormat.h's own header comment) - decoded here with
# a from-scratch Python reader, independent of CmdFormat.cpp's own, so this
# also catches a bug the two could otherwise share.
"$RCC" --link --target=z80 --format=cmd --out=puts.cmd build/puts_main.o build/trs80.o

python3 - "$PWD" <<'PY' || fail=1
import sys
d = sys.argv[1] + "/"
flat = open(d + "puts.flat", "rb").read()
cmd = open(d + "puts.cmd", "rb").read()

i = 0
chunks = []
transfer = None
while i < len(cmd):
    rec_type, raw_len = cmd[i], cmd[i + 1]
    i += 2
    if rec_type == 1:
        data_area = raw_len + 256 if raw_len < 3 else raw_len
        code_len = data_area - 2
        addr = cmd[i] | (cmd[i + 1] << 8)
        chunks.append((addr, cmd[i + 2:i + 2 + code_len]))
        i += 2 + code_len
    elif rec_type == 2:
        assert raw_len == 2
        transfer = cmd[i] | (cmd[i + 1] << 8)
        i += 2
    else:
        raise AssertionError(f"unexpected record type {rec_type}")

base = chunks[0][0]
assert transfer == base, f"expected transfer address {base}, got {transfer}"
payload = b"".join(bytes(c[1]) for c in chunks)
assert payload == flat, "cmd payload doesn't match the flat link"
print(f"PASS trs80_cmd_format_matches_raw_link (base={base} chunks={len(chunks)})")
PY

exit $fail
