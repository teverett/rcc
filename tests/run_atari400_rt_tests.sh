#!/usr/bin/env bash
# Tests src/rt/atari400/ (atari400.c, atari400_cio.c, atari400_gfx.c,
# atari400_hw.c) on
# py65's 6502 core through tests/atari400_sim.py: CIOV is a model of the
# Atari OS's Central I/O over E:/K:/S:/D:/C: devices, SIOV a model of SIO
# over in-memory disk drives, and POKEY/CONSOL are modeled registers.
#
# Each test is a C program plus a Python snippet: an optional setup(s) run on
# the Atari400Sim before the program starts, and an optional check(s, ret)
# run after it halts (by default ret must be 1).
#
# Usage: tests/run_atari400_rt_tests.sh [path/to/rcc]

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

ATARI_DIR="$ROOT_DIR/src/rt/atari400"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$ATARI_DIR"/*.h "$ATARI_DIR"/*.c .

fail=0
pass=0

# Library builds must be warning-free, on both 6502 targets.
for target in 6502 65c02; do
    for lib in atari400 atari400_cio atari400_gfx atari400_hw; do
        if "$RCC" --target="$target" --format=coff --out="${lib}_$target.o" "$lib.c" >"$lib.log" 2>&1 \
            && [ ! -s "$lib.log" ]; then
            echo "PASS ${lib}_builds_without_warnings_$target"
            pass=$((pass + 1))
        else
            echo "FAIL ${lib}_builds_without_warnings_$target"
            sed 's/^/    /' "$lib.log"
            fail=1
        fi
    done
done

cat >drive.py <<'PY'
import sys
sys.path.insert(0, sys.argv[3])
from atari400_sim import Atari400Sim
ns = {}
exec(open(sys.argv[2]).read(), ns)
s = Atari400Sim(sys.argv[1], vbi=ns.get("VBI", 0))
if "setup" in ns:
    ns["setup"](s)
ret = s.run()
if "check" in ns:
    ns["check"](s, ret)
else:
    assert ret == 1, "returned %r" % (ret,)
PY

# t NAME [gfx] [hw]: builds NAME.c, links it at $2000 with atari400.o,
# atari400_cio.o, and atari400_gfx.o/atari400_hw.o when named, and runs
# NAME.py's snippet.
t() {
    local name="$1"
    shift
    local objs=(atari400_6502.o atari400_cio_6502.o)
    for lib in "$@"; do objs+=("atari400_${lib}_6502.o"); done
    [ -f "$name.py" ] || : >"$name.py"
    if "$RCC" --target=6502 --format=coff "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=6502 --format=raw --base='$2000' --out="$name.flat" \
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
#include "atari400.h"
unsigned char buf[200];
int same(unsigned char *a, char *b, int n) {
    int i;
    for (i = 0; i < n; i = i + 1) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}
EOF

# --- Single-byte PUT/GET must clear ICBLL: a non-zero length means a buffer ---

cat >putch_clears_icbll.c <<'EOF'
#include "t.h"
int main() {
    atari_putch(65);
    if (atari_peek(840) != 0 || atari_peek(841) != 0) return 2;
    atari_puts("BC");
    atari_crout();
    return 1;
}
EOF
cat >putch_clears_icbll.py <<'EOF'
def setup(s):
    s.mem[0x348], s.mem[0x349] = 40, 0
    s.mem[0x344], s.mem[0x345] = 0x00, 0x06
    for i in range(40):
        s.mem[0x0600 + i] = ord("X")
def check(s, ret):
    assert ret == 1, ret
    assert s.out == [65, 66, 67, 155], s.out
EOF
t putch_clears_icbll

cat >getch_clears_icbll.c <<'EOF'
#include "t.h"
int main() {
    if (atari_getch() != 72) return 2;
    if (atari_getch() != 73) return 3;
    if (atari_getch() != ATARI_EOL) return 4;
    return 1;
}
EOF
cat >getch_clears_icbll.py <<'EOF'
def setup(s):
    s.lines = ["HI"]
    s.mem[0x348], s.mem[0x349] = 0, 1
    s.mem[0x344], s.mem[0x345] = 0x00, 0x06
def check(s, ret):
    assert ret == 1, ret
    assert all(b == 0 for b in [s.mem[0x0600 + i] for i in range(4)])
EOF
t getch_clears_icbll

cat >hello_text.c <<'EOF'
#include "t.h"
int main() {
    atari_clrscr();
    atari_puts("HELLO");
    atari_crout();
    atari_bell();
    return 1;
}
EOF
cat >hello_text.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.out == [125] + list(b"HELLO") + [155, 253], s.out
    assert all(c == (0, 11) for c in s.cio_calls), s.cio_calls
EOF
t hello_text

# --- The text-only object links on its own and stays small ---------------------

cat >core_only.c <<'EOF'
#include "atari400.h"
int main() {
    atari_puts("OK");
    atari_crout();
    return 1;
}
EOF
cat >core_only.py <<'EOF'
def check(s, ret):
    assert ret == 1 and s.out == [79, 75, 155], (ret, s.out)
EOF
if "$RCC" --target=6502 --format=coff core_only.c >core_only.log 2>&1 \
    && "$RCC" --link --target=6502 --format=raw --base='$2000' --out=core_only.flat \
        build/core_only.o atari400_6502.o >>core_only.log 2>&1 \
    && [ "$(wc -c <core_only.flat)" -lt 3584 ] \
    && python3 drive.py core_only.flat core_only.py "$SCRIPT_DIR" >>core_only.log 2>&1; then
    echo "PASS core_only_links_without_cio ($(wc -c <core_only.flat | tr -d ' ') bytes)"
    pass=$((pass + 1))
else
    echo "FAIL core_only_links_without_cio ($(wc -c <core_only.flat 2>/dev/null | tr -d ' ') bytes)"
    sed 's/^/    /' core_only.log
    fail=1
fi

# --- Memory helpers ------------------------------------------------------------

cat >peek_poke.c <<'EOF'
#include "t.h"
int main() {
    atari_poke(1536, 77);
    if (atari_peek(1536) != 77) return 2;
    atari_poke(1537, 255);
    if (atari_peek(1537) != 255) return 3;
    if (atari_addr(&buf[3]) != atari_addr(&buf[0]) + 3) return 4;
    return 1;
}
EOF
cat >peek_poke.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[1536] == 77 and s.mem[1537] == 255
EOF
t peek_poke

cat >addr_of_buffer.c <<'EOF'
#include "t.h"
int main() {
    int a;
    a = atari_addr(&buf[0]);
    atari_poke(a + 5, 99);
    if (buf[5] != 99) return 2;
    buf[6] = 42;
    if (atari_peek(a + 6) != 42) return 3;
    return 1;
}
EOF
t addr_of_buffer

# --- CIO core: X = IOCB * 16, ICCOM, status in Y ----------------------------------

cat >cio_x_register.c <<'EOF'
#include "t.h"
int main() {
    if (atari_status(3) != 133) return 2;
    if (atari_peek(832 + 48 + 2) != 13) return 3;
    if (atari_close(7) != 1) return 4;
    if (atari_last_status() != 1) return 5;
    return 1;
}
EOF
cat >cio_x_register.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cio_calls == [(3, 13), (7, 12)], s.cio_calls
EOF
t cio_x_register

cat >cio_status_cell.c <<'EOF'
#include "t.h"
int main() {
    if (atari_cio(5, 7, 0) != 133) return 2;
    if (atari_peek(832 + 80 + 3) != 133) return 3;
    if (atari_cio(0, 13, 0) != 1) return 4;
    if (atari_last_status() != 1) return 5;
    return 1;
}
EOF
cat >cio_status_cell.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cio_calls == [(5, 7), (0, 13)], s.cio_calls
EOF
t cio_status_cell

# --- OPEN / CLOSE ------------------------------------------------------------------

cat >open_close.c <<'EOF'
#include "t.h"
int main() {
    if (atari_open(1, "D1:NEW.DAT", ATARI_WRITE, 0) != 1) return 2;
    if (atari_open(1, "D1:NEW.DAT", ATARI_WRITE, 0) != 129) return 3;
    if (atari_close(1) != 1) return 4;
    if (atari_peek(832 + 16) != 255) return 5;
    if (atari_open(1, "D:NEW.DAT", ATARI_READ, 0) != 1) return 6;
    if (atari_close(1) != 1) return 7;
    return 1;
}
EOF
cat >open_close.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert "NEW.DAT" in s.files
EOF
t open_close

cat >open_errors.c <<'EOF'
#include "t.h"
int main() {
    if (atari_open(2, "Q:", ATARI_READ, 0) != 130) return 2;
    if (atari_open(2, "D1:MISSING.TXT", ATARI_READ, 0) != 170) return 3;
    if (atari_open(2, "D1:1BAD", ATARI_WRITE, 0) != 165) return 4;
    if (atari_open(2, "D9:X", ATARI_WRITE, 0) != 160) return 5;
    if (atari_open(2, "D1:LOCKED", ATARI_WRITE, 0) != 167) return 6;
    return 1;
}
EOF
cat >open_errors.py <<'EOF'
def setup(s):
    s.files["LOCKED"] = {"data": bytearray(b"x"), "locked": True, "first": 4}
EOF
t open_errors

# --- Records -------------------------------------------------------------------------

cat >record_roundtrip.c <<'EOF'
#include "t.h"
unsigned char line1[6] = {76, 73, 78, 69, 49, 155};
unsigned char line2[3] = {65, 66, 67};
int main() {
    if (atari_open(1, "D1:LINES.TXT", ATARI_WRITE, 0) != 1) return 2;
    if (atari_put_record(1, &line1[0], 40) != 1) return 3;
    if (atari_cio_count(1) != 6) return 4;
    if (atari_put_record(1, &line2[0], 3) != 1) return 5;
    atari_close(1);
    if (atari_open(1, "D1:LINES.TXT", ATARI_READ, 0) != 1) return 6;
    if (atari_get_record(1, &buf[0], 100) != 1) return 7;
    if (atari_cio_count(1) != 6 || !same(&buf[0], "LINE1", 5)) return 8;
    if (atari_get_record(1, &buf[0], 100) >= 128) return 9;
    if (atari_cio_count(1) != 4 || !same(&buf[0], "ABC", 3) || buf[3] != 155) return 10;
    if (atari_get_record(1, &buf[0], 100) != ATARI_EOF) return 11;
    atari_close(1);
    return 1;
}
EOF
cat >record_roundtrip.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.files["LINES.TXT"]["data"]) == b"LINE1\x9bABC\x9b"
EOF
t record_roundtrip

cat >record_truncated.c <<'EOF'
#include "t.h"
int main() {
    atari_open(1, "D1:LONG", ATARI_READ, 0);
    if (atari_get_record(1, &buf[0], 4) != ATARI_TRUNCATED) return 2;
    if (atari_cio_count(1) != 4 || !same(&buf[0], "ABCD", 4)) return 3;
    if (atari_get_record(1, &buf[0], 10) >= 128) return 4;
    if (!same(&buf[0], "XY", 2)) return 5;
    return 1;
}
EOF
cat >record_truncated.py <<'EOF'
def setup(s):
    s.files["LONG"] = {"data": bytearray(b"ABCDEFG\x9bXY\x9b"), "locked": False, "first": 4}
EOF
t record_truncated

# --- Characters (binary) --------------------------------------------------------------

cat >chars_roundtrip.c <<'EOF'
#include "t.h"
unsigned char data[5] = {0, 155, 255, 1, 128};
int main() {
    if (atari_open(3, "D1:BIN", ATARI_WRITE, 0) != 1) return 2;
    if (atari_put_chars(3, &data[0], 5) != 1) return 3;
    atari_close(3);
    atari_open(3, "D1:BIN", ATARI_READ, 0);
    if (atari_get_chars(3, &buf[0], 5) >= 128) return 4;
    if (atari_cio_count(3) != 5) return 5;
    if (buf[0] != 0 || buf[1] != 155 || buf[2] != 255 || buf[4] != 128) return 6;
    return 1;
}
EOF
cat >chars_roundtrip.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.files["BIN"]["data"]) == bytes([0, 155, 255, 1, 128])
EOF
t chars_roundtrip

cat >chars_eof.c <<'EOF'
#include "t.h"
int main() {
    atari_open(3, "D1:SHORT", ATARI_READ, 0);
    if (atari_get_chars(3, &buf[0], 10) != ATARI_EOF) return 2;
    if (atari_cio_count(3) != 3) return 3;
    if (!same(&buf[0], "abc", 3)) return 4;
    if (atari_put_chars(3, &buf[0], 1) != 135) return 5;
    return 1;
}
EOF
cat >chars_eof.py <<'EOF'
def setup(s):
    s.files["SHORT"] = {"data": bytearray(b"abc"), "locked": False, "first": 4}
EOF
t chars_eof

# --- Single bytes ----------------------------------------------------------------------

cat >byte_roundtrip.c <<'EOF'
#include "t.h"
int main() {
    int c;
    atari_open(4, "D1:B", ATARI_WRITE, 0);
    atari_put_byte(4, 200);
    atari_put_byte(4, 0);
    atari_close(4);
    atari_open(4, "D1:B", ATARI_READ, 0);
    if (atari_get_byte(4) != 200) return 2;
    c = atari_get_byte(4);
    if (c != 0) return 3;
    if (atari_last_status() != 3) return 4;
    if (atari_get_byte(4) != -1) return 5;
    if (atari_last_status() != ATARI_EOF) return 6;
    return 1;
}
EOF
t byte_roundtrip

cat >byte_append.c <<'EOF'
#include "t.h"
int main() {
    atari_open(4, "D1:LOG", ATARI_APPEND, 0);
    atari_put_byte(4, 90);
    atari_close(4);
    if (atari_put_byte(4, 1) != 133) return 2;
    return 1;
}
EOF
cat >byte_append.py <<'EOF'
def setup(s):
    s.files["LOG"] = {"data": bytearray(b"XY"), "locked": False, "first": 4}
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.files["LOG"]["data"]) == b"XYZ"
EOF
t byte_append

# --- STATUS --------------------------------------------------------------------------

cat >status_open.c <<'EOF'
#include "t.h"
int main() {
    if (atari_status(0) != 1) return 2;
    if (atari_status(2) != 133) return 3;
    atari_open(2, "C:", ATARI_WRITE, 0);
    if (atari_status(2) != 1) return 4;
    return 1;
}
EOF
cat >status_open.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [c for c in s.cio_calls if c[1] == 13] == [(0, 13), (2, 13), (2, 13)]
EOF
t status_open

cat >cassette.c <<'EOF'
#include "t.h"
unsigned char rec[4] = {84, 65, 80, 155};
int main() {
    atari_open(1, "C:", ATARI_WRITE, 0);
    atari_put_record(1, &rec[0], 4);
    atari_close(1);
    atari_open(1, "C:", ATARI_READ, 0);
    if (atari_get_record(1, &buf[0], 20) != 1) return 2;
    if (!same(&buf[0], "TAP", 3)) return 3;
    return 1;
}
EOF
cat >cassette.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert bytes(s.tape) == b"TAP\x9b"
EOF
t cassette

# --- XIO file management ---------------------------------------------------------------

cat >xio_rename_delete.c <<'EOF'
#include "t.h"
int main() {
    if (atari_rename(1, "D1:OLD,NEW") != 1) return 2;
    if (atari_open(1, "D1:OLD", ATARI_READ, 0) != 170) return 3;
    if (atari_delete(1, "D1:NEW") != 1) return 4;
    if (atari_delete(1, "D1:NEW") != 170) return 5;
    return 1;
}
EOF
cat >xio_rename_delete.py <<'EOF'
def setup(s):
    s.files["OLD"] = {"data": bytearray(b"1"), "locked": False, "first": 4}
def check(s, ret):
    assert ret == 1, ret
    assert s.files == {}
    assert (1, 32) in s.cio_calls and (1, 33) in s.cio_calls
EOF
t xio_rename_delete

cat >xio_lock_unlock.c <<'EOF'
#include "t.h"
int main() {
    if (atari_lock(2, "D1:KEEP") != 1) return 2;
    if (atari_delete(2, "D1:KEEP") != 167) return 3;
    if (atari_open(2, "D1:KEEP", ATARI_WRITE, 0) != 167) return 4;
    if (atari_unlock(2, "D1:KEEP") != 1) return 5;
    if (atari_delete(2, "D1:KEEP") != 1) return 6;
    return 1;
}
EOF
cat >xio_lock_unlock.py <<'EOF'
def setup(s):
    s.files["KEEP"] = {"data": bytearray(b"1"), "locked": False, "first": 4}
def check(s, ret):
    assert ret == 1, ret
    assert [c for (n, c) in s.cio_calls] == [35, 33, 3, 36, 33]
EOF
t xio_lock_unlock

cat >xio_format.c <<'EOF'
#include "t.h"
int main() {
    if (atari_format(1, "D1:") != 1) return 2;
    if (atari_open(1, "D1:A", ATARI_READ, 0) != 170) return 3;
    return 1;
}
EOF
cat >xio_format.py <<'EOF'
def setup(s):
    s.files["A"] = {"data": bytearray(b"1"), "locked": False, "first": 4}
def check(s, ret):
    assert ret == 1, ret
    assert s.cio_calls[0] == (1, 254)
EOF
t xio_format

cat >xio_generic.c <<'EOF'
#include "t.h"
int main() {
    if (atari_xio(33, 5, 0, 0, "D2:GONE") != 1) return 2;
    if (atari_peek(832 + 80 + 2) != 33) return 3;
    if (atari_xio(99, 5, 0, 0, "D1:GONE") != 168) return 4;
    return 1;
}
EOF
cat >xio_generic.py <<'EOF'
def setup(s):
    s.files["GONE"] = {"data": bytearray(), "locked": False, "first": 4}
def check(s, ret):
    assert ret == 1, ret
    assert "GONE" not in s.files
EOF
t xio_generic

cat >directory.c <<'EOF'
#include "t.h"
int main() {
    if (atari_open(1, "D1:*.*", ATARI_DIRECTORY, 0) != 1) return 2;
    if (atari_get_record(1, &buf[0], 40) >= 128) return 3;
    if (!same(&buf[0], "* README", 8)) return 4;
    if (atari_get_record(1, &buf[0], 40) >= 128) return 5;
    if (!same(&buf[0], "707 FREE SECTORS", 16)) return 6;
    return 1;
}
EOF
cat >directory.py <<'EOF'
def setup(s):
    s.files["README"] = {"data": bytearray(b"1"), "locked": True, "first": 4}
EOF
t directory

# --- NOTE / POINT ----------------------------------------------------------------------

cat >note_point.c <<'EOF'
#include "t.h"
int main() {
    int sector;
    unsigned char byte;
    atari_open(1, "D1:BIG", ATARI_READ, 0);
    atari_get_chars(1, &buf[0], 130);
    if (atari_note(1) != 1) return 2;
    sector = atari_note_sector(1);
    byte = atari_note_byte(1);
    if (sector != 9 || byte != 5) return 3;
    atari_get_chars(1, &buf[0], 10);
    if (atari_point(1, sector, byte) != 1) return 4;
    if (atari_get_byte(1) != 130) return 5;
    return 1;
}
EOF
cat >note_point.py <<'EOF'
def setup(s):
    s.files["BIG"] = {"data": bytearray(i & 255 for i in range(300)), "locked": False, "first": 8}
EOF
t note_point

cat >point_errors.c <<'EOF'
#include "t.h"
int main() {
    atari_open(1, "D1:BIG", ATARI_UPDATE, 0);
    if (atari_point(1, 8, 200) != 166) return 2;
    if (atari_point(1, 8, 2) != 1) return 3;
    atari_put_byte(1, 77);
    if (atari_note(2) < 128) return 4;
    return 1;
}
EOF
cat >point_errors.py <<'EOF'
def setup(s):
    s.files["BIG"] = {"data": bytearray(10), "locked": False, "first": 8}
def check(s, ret):
    assert ret == 1, ret
    assert s.files["BIG"]["data"][2] == 77
EOF
t point_errors

# --- Line input and keyboard -------------------------------------------------------------

cat >getline_basic.c <<'EOF'
#include "t.h"
int main() {
    if (atari_getline(&buf[0], 40) != 5) return 2;
    if (!same(&buf[0], "HELLO", 5) || buf[5] != 0) return 3;
    if (atari_getline(&buf[0], 40) != 0 || buf[0] != 0) return 4;
    return 1;
}
EOF
cat >getline_basic.py <<'EOF'
def setup(s):
    s.lines = ["HELLO", ""]
EOF
t getline_basic

cat >getline_truncated.c <<'EOF'
#include "t.h"
int main() {
    if (atari_getline(&buf[0], 4) != 3) return 2;
    if (!same(&buf[0], "ABC", 3) || buf[3] != 0) return 3;
    if (atari_getline(&buf[0], 10) != 2 || !same(&buf[0], "NX", 2)) return 4;
    return 1;
}
EOF
cat >getline_truncated.py <<'EOF'
def setup(s):
    s.lines = ["ABCDEF", "NX"]
EOF
t getline_truncated

cat >getkey_opens_k.c <<'EOF'
#include "t.h"
int main() {
    if (atari_getkey() != 65) return 2;
    if (atari_getkey() != 27) return 3;
    return 1;
}
EOF
cat >getkey_opens_k.py <<'EOF'
def setup(s):
    s.keys = [65, 27]
def check(s, ret):
    assert ret == 1, ret
    assert s.cio_calls == [(7, 12), (7, 3), (7, 7), (7, 7)], s.cio_calls
    assert s.open[7] == ("K", 4)
EOF
t getkey_opens_k

cat >keypressed.c <<'EOF'
#include "t.h"
int main() {
    if (atari_keypressed()) return 2;
    atari_poke(764, 63);
    if (!atari_keypressed()) return 3;
    atari_clearkey();
    if (atari_keypressed()) return 4;
    if (atari_peek(764) != 255) return 5;
    return 1;
}
EOF
t keypressed

cat >keypressed_after_getkey.c <<'EOF'
#include "t.h"
int main() {
    atari_poke(764, 12);
    if (!atari_keypressed()) return 2;
    if (atari_getkey() != 155) return 3;
    if (atari_keypressed()) return 4;
    return 1;
}
EOF
cat >keypressed_after_getkey.py <<'EOF'
def setup(s):
    s.keys = [155]
EOF
t keypressed_after_getkey

# --- Cursor and margins --------------------------------------------------------------------

cat >position.c <<'EOF'
#include "t.h"
int main() {
    atari_position(300, 17);
    if (atari_cursor_col() != 300 || atari_cursor_row() != 17) return 2;
    if (atari_peek(85) != 44 || atari_peek(86) != 1 || atari_peek(84) != 17) return 3;
    atari_position(5, 0);
    if (atari_cursor_col() != 5 || atari_cursor_row() != 0) return 4;
    return 1;
}
EOF
t position

cat >cursor_margins.c <<'EOF'
#include "t.h"
int main() {
    atari_cursor(0);
    if (atari_peek(752) != 1) return 2;
    atari_cursor(1);
    if (atari_peek(752) != 0) return 3;
    atari_margins(0, 39);
    if (atari_peek(82) != 0 || atari_peek(83) != 39) return 4;
    atari_margins(2, 30);
    if (atari_peek(82) != 2 || atari_peek(83) != 30) return 5;
    return 1;
}
EOF
t cursor_margins

# --- Graphics -------------------------------------------------------------------------------

cat >graphics_open.c <<'EOF'
#include "t.h"
int main() {
    if (atari_graphics(7) != 1) return 2;
    if (atari_peek(832 + 96 + 10) != 28 || atari_peek(832 + 96 + 11) != 7) return 3;
    if (atari_graphics(24) != 1) return 4;
    if (atari_peek(832 + 96 + 10) != 12 || atari_peek(832 + 96 + 11) != 8) return 5;
    if (atari_graphics(32 + 16 + 3) != 1) return 6;
    if (atari_peek(832 + 96 + 10) != 44) return 7;
    return 1;
}
EOF
cat >graphics_open.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.cio_calls == [(6, 12), (6, 3), (6, 12), (6, 3), (6, 12), (6, 3)], s.cio_calls
    assert s.mode == 3 and not s.split and not s.cleared
EOF
t graphics_open gfx

cat >graphics_addrs.c <<'EOF'
#include "t.h"
int main() {
    atari_graphics(8);
    if (atari_screen_addr() != 30720) return 2;
    if (atari_dlist_addr() != 27776) return 3;
    if (atari_graphics(15) != 145) return 4;
    return 1;
}
EOF
cat >graphics_addrs.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mode == 8 and s.split
EOF
t graphics_addrs gfx

cat >plot_locate.c <<'EOF'
#include "t.h"
int main() {
    atari_graphics(5);
    atari_color(2);
    if (atari_plot(10, 20) != 1) return 2;
    atari_color(3);
    atari_plot(79, 39);
    if (atari_locate(10, 20) != 2) return 3;
    if (atari_locate(79, 39) != 3) return 4;
    if (atari_locate(11, 20) != 0) return 5;
    if (atari_plot(80, 0) != 141) return 6;
    if (atari_locate(0, 40) != -1) return 7;
    return 1;
}
EOF
cat >plot_locate.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.pixels[(10, 20)] == 2 and s.pixels[(79, 39)] == 3
EOF
t plot_locate gfx

cat >plot_masks_color.c <<'EOF'
#include "t.h"
int main() {
    atari_graphics(24);
    atari_color(3);
    atari_plot(319, 191);
    if (atari_locate(319, 191) != 1) return 2;
    return 1;
}
EOF
t plot_masks_color gfx

cat >drawto.c <<'EOF'
#include "t.h"
int main() {
    atari_graphics(3);
    atari_color(1);
    atari_plot(0, 0);
    if (atari_drawto(5, 0) != 1) return 2;
    atari_color(2);
    if (atari_drawto(5, 4) != 1) return 3;
    if (atari_locate(3, 0) != 1 || atari_locate(5, 2) != 2) return 4;
    if (atari_drawto(50, 0) != 141) return 5;
    return 1;
}
EOF
cat >drawto.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.drawn[:2] == [(17, (0, 0), (5, 0), 1), (17, (5, 0), (5, 4), 2)], s.drawn
    assert [c for c in s.cio_calls if c[1] == 17] == [(6, 17), (6, 17), (6, 17)]
EOF
t drawto gfx

cat >fill.c <<'EOF'
#include "t.h"
int main() {
    atari_graphics(3);
    atari_color(1);
    atari_plot(10, 0);
    atari_drawto(10, 3);
    atari_plot(2, 3);
    if (atari_fill(2, 0, 3) != 1) return 2;
    if (atari_locate(5, 1) != 3) return 3;
    if (atari_locate(10, 1) != 1) return 4;
    if (atari_locate(11, 1) != 0) return 5;
    return 1;
}
EOF
cat >fill.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x2FD] == 3 and s.drawn[-1][0] == 18
EOF
t fill gfx

cat >setcolor.c <<'EOF'
#include "t.h"
int main() {
    atari_setcolor(0, 2, 8);
    atari_setcolor(4, 15, 14);
    atari_setcolor(2, 0, 7);
    atari_setcolor(5, 1, 1);
    if (atari_peek(708) != 40 || atari_peek(712) != 254 || atari_peek(710) != 6) return 2;
    if (atari_peek(713) != 0) return 3;
    return 1;
}
EOF
t setcolor gfx

cat >setpcolor.c <<'EOF'
#include "t.h"
int main() {
    atari_setpcolor(0, 4, 10);
    atari_setpcolor(3, 12, 2);
    if (atari_peek(704) != 74 || atari_peek(707) != 194) return 2;
    if (atari_peek(705) != 0) return 3;
    return 1;
}
EOF
t setpcolor gfx

# --- POKEY sound ------------------------------------------------------------------------------

cat >sound.c <<'EOF'
#include "t.h"
int main() {
    atari_sound(0, 121, 10, 8);
    atari_sound(3, 60, 12, 15);
    return 1;
}
EOF
cat >sound.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.pokey == [(0xD208, 0), (0xD20F, 3), (0xD200, 121), (0xD201, 0xA8),
                       (0xD208, 0), (0xD20F, 3), (0xD206, 60), (0xD207, 0xCF)], s.pokey
EOF
t sound hw

cat >sound_off_audctl.c <<'EOF'
#include "t.h"
int main() {
    atari_audctl(80);
    atari_sound_off();
    return 1;
}
EOF
cat >sound_off_audctl.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.pokey == [(0xD208, 80), (0xD201, 0), (0xD203, 0), (0xD205, 0), (0xD207, 0)], s.pokey
EOF
t sound_off_audctl hw

# --- Controllers and console keys --------------------------------------------------------------

cat >sticks.c <<'EOF'
#include "t.h"
int main() {
    if (atari_stick(0) != 15 || atari_strig(0) != 1) return 2;
    if (atari_stick(1) != 14 || atari_strig(3) != 0) return 3;
    if (atari_stick(2) != 11) return 4;
    return 1;
}
EOF
cat >sticks.py <<'EOF'
def setup(s):
    s.mem[0x279] = 14
    s.mem[0x27A] = 11
    s.mem[0x287] = 0
EOF
t sticks hw

cat >paddles.c <<'EOF'
#include "t.h"
int main() {
    if (atari_paddle(0) != 228 || atari_ptrig(0) != 1) return 2;
    if (atari_paddle(7) != 1 || atari_ptrig(5) != 0) return 3;
    return 1;
}
EOF
cat >paddles.py <<'EOF'
def setup(s):
    s.mem[0x277] = 1
    s.mem[0x281] = 0
EOF
t paddles hw

cat >consol_none.c <<'EOF'
#include "t.h"
int main() {
    return atari_consol();
}
EOF
cat >consol_none.py <<'EOF'
def setup(s):
    s.consol = 0x0F
def check(s, ret):
    assert ret == 7, ret
EOF
t consol_none hw

cat >consol_start.c <<'EOF'
#include "t.h"
int main() {
    return atari_consol();
}
EOF
cat >consol_start.py <<'EOF'
def setup(s):
    s.consol = 0x0A
def check(s, ret):
    assert ret == 2, ret
EOF
t consol_start hw

# --- Clock -------------------------------------------------------------------------------------

cat >jiffy.c <<'EOF'
#include "t.h"
int main() {
    return atari_jiffy();
}
EOF
cat >jiffy.py <<'EOF'
def setup(s):
    s.mem[0x14] = 77
def check(s, ret):
    assert ret == 77, ret
EOF
t jiffy hw

cat >delay.c <<'EOF'
#include "t.h"
int main() {
    unsigned char start;
    start = atari_jiffy();
    atari_delay(3);
    return atari_jiffy() - start;
}
EOF
cat >delay.py <<'EOF'
VBI = 500
def check(s, ret):
    assert ret == 3, ret
EOF
t delay hw

# --- SIO -----------------------------------------------------------------------------------------

cat >sio_read_write.c <<'EOF'
#include "t.h"
int main() {
    unsigned char i;
    if (atari_read_sector(1, 360, &buf[0]) != 1) return 2;
    if (buf[0] != 104 || buf[127] != 231) return 3;
    for (i = 0; i < 128; i = i + 1) buf[i] = i ^ 85;
    if (atari_write_sector(1, 5, &buf[0]) != 1) return 4;
    if (atari_read_sector(1, 721, &buf[0]) != 144) return 5;
    return 1;
}
EOF
cat >sio_read_write.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.sectors[(1, 5)] == bytes(i ^ 85 for i in range(128))
    dev, unit, cmd, dstats, buf, length, aux = s.sio_calls[1]
    assert (dev, unit, cmd, dstats, length, aux) == (0x31, 1, 0x57, 0x80, 128, 5)
    assert s.mem[0x306] == 31
EOF
t sio_read_write hw

cat >sio_status.c <<'EOF'
#include "t.h"
int main() {
    if (atari_drive_status(1, &buf[0]) != 1) return 2;
    if (buf[0] != 16 || buf[2] != 224) return 3;
    if (atari_drive_status(2, &buf[0]) != 138) return 4;
    if (atari_sio(49, 1, 33, 0, &buf[0], 0, 0) != 139) return 5;
    return 1;
}
EOF
cat >sio_status.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert [c[2] for c in s.sio_calls] == [0x53, 0x53, 33]
EOF
t sio_status hw

# --- Second cases for the functions above ---------------------------------------

cat >rename_errors.c <<'EOF'
#include "t.h"
int main() {
    if (atari_rename(1, "D1:NOPE,NEW") != 170) return 2;
    if (atari_rename(1, "D1:SAFE,NEW") != 167) return 3;
    if (atari_rename(1, "D1:SAFE,9X") != 165) return 4;
    if (atari_rename(1, "D2:OK,DONE") != 1) return 5;
    return 1;
}
EOF
cat >rename_errors.py <<'EOF'
def setup(s):
    s.files["SAFE"] = {"data": bytearray(), "locked": True, "first": 4}
    s.files["OK"] = {"data": bytearray(), "locked": False, "first": 44}
def check(s, ret):
    assert ret == 1, ret
    assert sorted(s.files) == ["DONE", "SAFE"]
EOF
t rename_errors

cat >lock_read_only.c <<'EOF'
#include "t.h"
int main() {
    atari_lock(1, "D1:DOC");
    if (atari_open(1, "D1:DOC", ATARI_READ, 0) != 1) return 2;
    atari_close(1);
    if (atari_open(1, "D1:DOC", ATARI_APPEND, 0) != 167) return 3;
    atari_unlock(1, "D1:DOC");
    if (atari_open(1, "D1:DOC", ATARI_APPEND, 0) != 1) return 4;
    return 1;
}
EOF
cat >lock_read_only.py <<'EOF'
def setup(s):
    s.files["DOC"] = {"data": bytearray(b"1"), "locked": False, "first": 4}
EOF
t lock_read_only

cat >format_bad_drive.c <<'EOF'
#include "t.h"
int main() {
    if (atari_format(1, "D9:") != 160) return 2;
    if (atari_format(1, "Q:") != 130) return 3;
    return 1;
}
EOF
cat >format_bad_drive.py <<'EOF'
def setup(s):
    s.files["A"] = {"data": bytearray(b"1"), "locked": False, "first": 4}
def check(s, ret):
    assert ret == 1, ret
    assert "A" in s.files
EOF
t format_bad_drive

cat >note_start.c <<'EOF'
#include "t.h"
int main() {
    atari_open(2, "D1:F", ATARI_READ, 0);
    if (atari_note(2) != 1) return 2;
    if (atari_note_sector(2) != 44 || atari_note_byte(2) != 0) return 3;
    atari_get_chars(2, &buf[0], 124);
    atari_note(2);
    if (atari_note_sector(2) != 44 || atari_note_byte(2) != 124) return 4;
    atari_get_byte(2);
    atari_note(2);
    if (atari_note_sector(2) != 45 || atari_note_byte(2) != 0) return 5;
    return 1;
}
EOF
cat >note_start.py <<'EOF'
def setup(s):
    s.files["F"] = {"data": bytearray(200), "locked": False, "first": 44}
EOF
t note_start

cat >getch_two_lines.c <<'EOF'
#include "t.h"
int main() {
    if (atari_getch() != 49) return 2;
    if (atari_getch() != ATARI_EOL) return 3;
    if (atari_getch() != 50) return 4;
    return 1;
}
EOF
cat >getch_two_lines.py <<'EOF'
def setup(s):
    s.lines = ["1", "2"]
def check(s, ret):
    assert ret == 1, ret
    assert s.cio_calls == [(0, 7)] * 3, s.cio_calls
EOF
t getch_two_lines

cat >bell_clrscr.c <<'EOF'
#include "atari400.h"
int main() {
    atari_bell();
    atari_clrscr();
    atari_bell();
    return 1;
}
EOF
cat >bell_clrscr.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.out == [253, 125, 253], s.out
EOF
t bell_clrscr

cat >position_corner.c <<'EOF'
#include "t.h"
int main() {
    atari_position(39, 23);
    if (atari_cursor_col() != 39 || atari_cursor_row() != 23) return 2;
    atari_putch(42);
    return 1;
}
EOF
cat >position_corner.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x54] == 23 and s.mem[0x55] == 39 and s.mem[0x56] == 0
    assert s.cio_calls == [(0, 11)]
EOF
t position_corner

cat >cursor_margins_no_cio.c <<'EOF'
#include "atari400.h"
int main() {
    atari_margins(1, 38);
    atari_cursor(5);
    atari_putch(65);
    return 1;
}
EOF
cat >cursor_margins_no_cio.py <<'EOF'
def setup(s):
    s.mem[0x2F0] = 1
def check(s, ret):
    assert ret == 1, ret
    assert s.mem[0x52] == 1 and s.mem[0x53] == 38 and s.mem[0x2F0] == 0
    assert s.cio_calls == [(0, 11)]
EOF
t cursor_margins_no_cio

cat >fill_to_edge.c <<'EOF'
#include "t.h"
int main() {
    atari_graphics(19);
    atari_color(2);
    atari_plot(36, 5);
    if (atari_fill(36, 6, 1) != 1) return 2;
    if (atari_locate(39, 5) != 1 || atari_locate(39, 6) != 1) return 3;
    if (atari_locate(35, 6) != 0) return 4;
    return 1;
}
EOF
t fill_to_edge gfx

cat >setcolor_masks.c <<'EOF'
#include "t.h"
int main() {
    atari_setcolor(1, 255, 255);
    atari_setcolor(3, 16, 1);
    if (atari_peek(709) != 254 || atari_peek(711) != 0) return 2;
    return 1;
}
EOF
t setcolor_masks gfx

cat >setpcolor_masks.c <<'EOF'
#include "t.h"
int main() {
    atari_setpcolor(5, 3, 15);
    atari_setpcolor(2, 17, 4);
    if (atari_peek(705) != 62 || atari_peek(706) != 20) return 2;
    return 1;
}
EOF
t setpcolor_masks gfx

cat >addrs_mode0.c <<'EOF'
#include "t.h"
int main() {
    atari_graphics(0);
    if (atari_screen_addr() != 28672) return 2;
    if (atari_dlist_addr() != 27648) return 3;
    return 1;
}
EOF
t addrs_mode0 gfx

cat >audctl_after_sound.c <<'EOF'
#include "t.h"
int main() {
    atari_sound(1, 81, 10, 4);
    atari_audctl(1);
    return 1;
}
EOF
cat >audctl_after_sound.py <<'EOF'
def check(s, ret):
    assert ret == 1, ret
    assert s.pokey[-3:] == [(0xD202, 81), (0xD203, 0xA4), (0xD208, 1)], s.pokey
EOF
t audctl_after_sound hw

cat >sticks_all.c <<'EOF'
#include "t.h"
int main() {
    unsigned char n;
    for (n = 0; n < 4; n = n + 1) {
        if (atari_stick(n) != n + 5) return 10 + n;
        if (atari_strig(n) != (n & 1)) return 20 + n;
    }
    return 1;
}
EOF
cat >sticks_all.py <<'EOF'
def setup(s):
    for n in range(4):
        s.mem[0x278 + n] = n + 5
        s.mem[0x284 + n] = n & 1
EOF
t sticks_all hw

cat >paddles_all.c <<'EOF'
#include "t.h"
int main() {
    unsigned char n;
    for (n = 0; n < 8; n = n + 1) {
        if (atari_paddle(n) != n * 20 + 1) return 10 + n;
        if (atari_ptrig(n) != (n > 3)) return 20 + n;
    }
    return 1;
}
EOF
cat >paddles_all.py <<'EOF'
def setup(s):
    for n in range(8):
        s.mem[0x270 + n] = n * 20 + 1
        s.mem[0x27C + n] = 1 if n > 3 else 0
EOF
t paddles_all hw

cat >delay_zero.c <<'EOF'
#include "t.h"
int main() {
    atari_delay(0);
    return atari_jiffy();
}
EOF
cat >delay_zero.py <<'EOF'
def setup(s):
    s.mem[0x14] = 9
def check(s, ret):
    assert ret == 9, ret
EOF
t delay_zero hw

cat >sio_write_read_back.c <<'EOF'
#include "t.h"
int main() {
    unsigned char i;
    for (i = 0; i < 128; i = i + 1) buf[i] = 200 - i;
    if (atari_write_sector(2, 720, &buf[0]) != 1) return 2;
    for (i = 0; i < 128; i = i + 1) buf[i] = 0;
    if (atari_read_sector(2, 720, &buf[0]) != 1) return 3;
    if (buf[0] != 200 || buf[127] != 73) return 4;
    if (atari_write_sector(3, 1, &buf[0]) != 138) return 5;
    return 1;
}
EOF
cat >sio_write_read_back.py <<'EOF'
def setup(s):
    s.drives = {1, 2}
def check(s, ret):
    assert ret == 1, ret
    assert [c[1] for c in s.sio_calls] == [2, 2, 3]
EOF
t sio_write_read_back hw

echo "$pass passed"
exit $fail
