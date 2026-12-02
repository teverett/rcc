#!/usr/bin/env bash
# Exercises every function in src/rt/ace/ace.c for real under a real, independent Z80 core
# (`z80-python`, same package tests/run_sol20_rt_tests.sh/run_zx81_rt_tests.sh use). ace.c reaches
# its keyboard/speaker/tape entirely through port $FE (see ace.h's own header comment), so each
# port-based test here supplies z80-python's own read_port/write_port callbacks; the video and
# character-set tests instead read Display RAM/Character set RAM straight out of the simulated
# memory array, since both are plain memory-mapped (no port I/O at all).
#
# Usage: tests/run_ace_rt_tests.sh [path/to/rcc]

set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
RCC="$ROOT_DIR/build/bin/rcc"
for arg in "$@"; do
    case "$arg" in
        *) RCC="$arg" ;;
    esac
done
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

# Shared harness: runs a .flat image (linked at $8000, plain z80's own default base) on a real Z80
# core. `read_spec` is "port:value" (exact 16-bit port match, same A:n convention
# tests/run_zx81_rt_tests.sh's own zx81_key_row test uses) or "*:value" (any port); defaults to
# 0xFF with no match. Every write is recorded with its own port masked to 8 bits (OUT (n),A/IN
# A,(n) put A on the address bus's own upper byte too - same masking
# tests/run_sol20_rt_tests.sh's own comment explains). Prints
# "HL=<int>|WRITES=<port>:<value>,...|DISPLAY=<hex>|CHARSET=<hex>".
run_z80() {
    python3 - "$1" "${2:-}" <<'PY'
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()
read_spec = sys.argv[2]

base = 0x8000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data

writes = []


def write_port(port, value):
    writes.append((port & 0xFF, value))


def read_port(port):
    if read_spec:
        want_port, want_value = read_spec.split(":")
        if want_port == "*" or port == int(want_port, 0):
            return int(want_value, 0)
    return 0xFF


cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=read_port, write_port=write_port)
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:  # "halt: jp halt"
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")

hl = (cpu.h << 8) | cpu.l
display = memory[0x2400:0x2400 + 768]
charset = memory[0x2C00:0x2C00 + 1024]
sys.stdout.write(
    str(hl) + "|" + ",".join(f"{p}:{v}" for p, v in writes) + "|" + display.hex() + "|" + charset.hex()
)
PY
}

cp "$ROOT_DIR/src/rt/ace/ace.h" "$ROOT_DIR/src/rt/ace/ace.c" .
"$RCC" --target=z80 --format=coff ace.c >/dev/null

# --- Video: ace_cls() -----------------------------------------------------

# ace_cls() fills every one of Display RAM's 768 bytes with a space and touches no port.
cat >cls_main.c <<'EOF'
#include "ace.h"
int main() {
    ace_cls();
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff cls_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=cls.flat build/cls_main.o build/ace.o
result="$(run_z80 "$PWD/cls.flat")" || { echo "FAIL ace_cls: $result" >&2; fail=1; }
IFS='|' read -r _ writes display _ <<<"$result"
python3 - "$writes" "$display" <<'PY' || fail=1
import sys
writes = sys.argv[1]
display = bytes.fromhex(sys.argv[2])
assert writes == "", f"expected no port writes, got {writes!r}"
assert display == b" " * 768, "expected every one of Display RAM's 768 bytes to read as a space"
print("PASS ace_cls_clears_display_file")
PY

# --- Video: ace_print()/ace_putchar() wrap-and-scroll ----------------------

# ace_print() writes each character at the cursor, left to right, starting at Display RAM's own
# first row/column.
cat >print_main.c <<'EOF'
#include "ace.h"
int main() {
    ace_cls();
    ace_print("HI");
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff print_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=print.flat build/print_main.o build/ace.o
result="$(run_z80 "$PWD/print.flat")" || { echo "FAIL ace_print: $result" >&2; fail=1; }
IFS='|' read -r _ _ display _ <<<"$result"
python3 - "$display" <<'PY' || fail=1
import sys
display = bytes.fromhex(sys.argv[1])
assert display[0:2] == b"HI", f"expected 'HI' at Display RAM's first two bytes, got {display[0:2]!r}"
assert display[2:] == b" " * 766, "expected every other byte of Display RAM to still read as a space"
print("PASS ace_print_writes_to_display_file")
PY

# ace_putchar() wraps to column 0 of the next row once 32 characters have been written to a row.
cat >wrap_main.c <<'EOF'
#include "ace.h"
int main() {
    int i;
    ace_cls();
    i = 0;
    while (i < ACE_COLS) {
        ace_putchar('A');
        i = i + 1;
    }
    ace_putchar('X');
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff wrap_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=wrap.flat build/wrap_main.o build/ace.o
result="$(run_z80 "$PWD/wrap.flat")" || { echo "FAIL ace_putchar wrap: $result" >&2; fail=1; }
IFS='|' read -r _ _ display _ <<<"$result"
python3 - "$display" <<'PY' || fail=1
import sys
display = bytes.fromhex(sys.argv[1])
assert display[0:32] == b"A" * 32, "expected the first row filled with 32 'A's"
assert display[32] == ord('X'), "expected 'X' to wrap onto the start of the second row"
print("PASS ace_putchar_wraps_to_next_row")
PY

# --- Character set RAM: ace_define_char() ---------------------------------

# ace_define_char(0, ...) writes its 8-byte pattern at Character set RAM's own first 8 bytes and
# touches nothing else in that 1K region.
cat >charset0_main.c <<'EOF'
#include "ace.h"
int main() {
    unsigned char pattern[8];
    pattern[0] = 1;
    pattern[1] = 2;
    pattern[2] = 3;
    pattern[3] = 4;
    pattern[4] = 5;
    pattern[5] = 6;
    pattern[6] = 7;
    pattern[7] = 8;
    ace_define_char(0, &pattern[0]);
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff charset0_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=charset0.flat build/charset0_main.o build/ace.o
result="$(run_z80 "$PWD/charset0.flat")" || { echo "FAIL ace_define_char(0): $result" >&2; fail=1; }
IFS='|' read -r _ _ _ charset <<<"$result"
python3 - "$charset" <<'PY' || fail=1
import sys
charset = bytes.fromhex(sys.argv[1])
assert charset[0:8] == bytes(range(1, 9)), f"expected pattern at offset 0, got {charset[0:8].hex()}"
assert charset[8:] == b"\x00" * (1024 - 8), "expected every other byte of Character set RAM to stay zero"
print("PASS ace_define_char_writes_character_zero")
PY

# ace_define_char(5, ...) writes at offset 5*8=40, confirming the code-to-offset multiply.
cat >charset5_main.c <<'EOF'
#include "ace.h"
int main() {
    unsigned char pattern[8];
    int i;
    i = 0;
    while (i < 8) {
        pattern[i] = 170;
        i = i + 1;
    }
    ace_define_char(5, &pattern[0]);
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff charset5_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=charset5.flat build/charset5_main.o build/ace.o
result="$(run_z80 "$PWD/charset5.flat")" || { echo "FAIL ace_define_char(5): $result" >&2; fail=1; }
IFS='|' read -r _ _ _ charset <<<"$result"
python3 - "$charset" <<'PY' || fail=1
import sys
charset = bytes.fromhex(sys.argv[1])
assert charset[40:48] == b"\xAA" * 8, f"expected pattern at offset 40, got {charset[40:48].hex()}"
assert charset[0:40] == b"\x00" * 40, "expected bytes before offset 40 to stay zero"
assert charset[48:] == b"\x00" * (1024 - 48), "expected bytes after offset 48 to stay zero"
print("PASS ace_define_char_writes_character_five_at_its_own_offset")
PY

# --- Keyboard: ace_key_row() -----------------------------------------------

# ace_key_row(0) selects half-row $FE on the upper address byte and reads port $FE - the same
# A:n port-address mechanism tests/run_zx81_rt_tests.sh's own zx81_key_row test checks.
cat >key0_main.c <<'EOF'
#include "ace.h"
int main() {
    return ace_key_row(0);
}
EOF
"$RCC" --target=z80 --format=coff key0_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=key0.flat build/key0_main.o build/ace.o
want_port=$(( (0xFE << 8) | 0xFE ))
result="$(run_z80 "$PWD/key0.flat" "$want_port:17")" || { echo "FAIL ace_key_row(0): $result" >&2; fail=1; }
IFS='|' read -r hl _ <<<"$result"
python3 - "$hl" <<'PY' || fail=1
import sys
hl = int(sys.argv[1])
assert hl == 17, f"expected ace_key_row(0) == 17 (the row-0-only read_port answer), got {hl}"
print("PASS ace_key_row_zero_selects_fe_on_upper_address_byte")
PY

# ace_key_row(7) selects half-row $7F (the last row in the table) the same way.
cat >key7_main.c <<'EOF'
#include "ace.h"
int main() {
    return ace_key_row(7);
}
EOF
"$RCC" --target=z80 --format=coff key7_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=key7.flat build/key7_main.o build/ace.o
want_port=$(( (0x7F << 8) | 0xFE ))
result="$(run_z80 "$PWD/key7.flat" "$want_port:9")" || { echo "FAIL ace_key_row(7): $result" >&2; fail=1; }
IFS='|' read -r hl _ <<<"$result"
python3 - "$hl" <<'PY' || fail=1
import sys
hl = int(sys.argv[1])
assert hl == 9, f"expected ace_key_row(7) == 9 (the row-7-only read_port answer), got {hl}"
print("PASS ace_key_row_seven_selects_7f_on_upper_address_byte")
PY

# --- Speaker / tape: ace_speaker_out()/ace_click()/ace_ear_in() ------------

# ace_speaker_out(value) issues exactly one OUT to port $FE with that byte - nothing else
# observable.
cat >speaker_main.c <<'EOF'
#include "ace.h"
int main() {
    ace_speaker_out(8);
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff speaker_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=speaker.flat build/speaker_main.o build/ace.o
result="$(run_z80 "$PWD/speaker.flat")" || { echo "FAIL ace_speaker_out: $result" >&2; fail=1; }
IFS='|' read -r _ writes _ _ <<<"$result"
python3 - "$writes" <<'PY' || fail=1
import sys
writes = sys.argv[1]
assert writes == "254:8", f"expected exactly one write (254:8), got {writes!r}"
print("PASS ace_speaker_out_writes_value_to_port_fe")
PY

# ace_click() is ace_speaker_out(0): one OUT to port $FE with value 0.
cat >click_main.c <<'EOF'
#include "ace.h"
int main() {
    ace_click();
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff click_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=click.flat build/click_main.o build/ace.o
result="$(run_z80 "$PWD/click.flat")" || { echo "FAIL ace_click: $result" >&2; fail=1; }
IFS='|' read -r _ writes _ _ <<<"$result"
python3 - "$writes" <<'PY' || fail=1
import sys
writes = sys.argv[1]
assert writes == "254:0", f"expected exactly one write (254:0), got {writes!r}"
print("PASS ace_click_writes_zero_to_port_fe")
PY

# ace_ear_in() returns exactly the byte read from port $FE (any port, since this primitive
# doesn't preload a half-row select byte into A first).
cat >earin_main.c <<'EOF'
#include "ace.h"
int main() {
    return ace_ear_in();
}
EOF
"$RCC" --target=z80 --format=coff earin_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=earin.flat build/earin_main.o build/ace.o
result="$(run_z80 "$PWD/earin.flat" "*:32")" || { echo "FAIL ace_ear_in: $result" >&2; fail=1; }
IFS='|' read -r hl _ <<<"$result"
python3 - "$hl" <<'PY' || fail=1
import sys
hl = int(sys.argv[1])
assert hl == 32, f"expected ace_ear_in() == 32 (ACE_EAR_IN_BIT), got {hl}"
print("PASS ace_ear_in_returns_byte_from_port_fe")
PY

exit $fail
