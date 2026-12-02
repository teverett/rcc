#!/usr/bin/env bash
# Exercises src/rt/sol20/sol20.c's public functions for real under a real, independent Z80 core
# (`z80-python`, same package tests/run_imsai_rt_tests.sh uses). sol20.c reaches its serial port
# and keyboard entirely through `IN`/`OUT` (see sol20.h's own header comment), so each port-based
# test here supplies z80-python's own `read_port`/`write_port` callbacks; the video tests instead
# read Display RAM straight out of the simulated memory array, since that half of sol20.c is
# plain memory-mapped (no port I/O at all).
#
# One real Z80 hardware quirk this harness has to account for, same as run_imsai_rt_tests.sh:
# `OUT (n),A`/`IN A,(n)` put A/the port's own immediate on the address bus's own upper byte too,
# so every `write_port`/`read_port` callback here masks its own `port` argument down to 8 bits.
#
# Usage: tests/run_sol20_rt_tests.sh [path/to/rcc]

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

# Common synthetic-hardware harness: SDI status port ($F8) and auxiliary status port ($FA) each
# always report whatever fixed byte the caller picks (so every busy-wait loop here runs exactly
# once), the SDI data port ($F9) and keyboard data port ($FC) read back a fixed byte, and every
# write to the SDI data port is recorded in order - enough to check sol20.c's own primitives
# directly without needing a model of a real UART/keyboard controller at all.
#
# Also dumps the final value of Display RAM ($CC00-$CFFF) so the video tests can check it
# straight out of memory - sol20_putc()/sol20_cls() never touch a port.
run_z80() {
    # $1 = .flat path, $2 = SDI status byte, $3 = SDI data-port read value, $4 = aux status byte,
    # $5 = keyboard data-port read value
    python3 - "$1" "$2" "${3:-0}" "${4:-0xFF}" "${5:-0}" <<'PY'
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()
sdi_status_value = int(sys.argv[2], 0)
sdi_data_in_value = int(sys.argv[3], 0)
aux_status_value = int(sys.argv[4], 0)
kbd_data_in_value = int(sys.argv[5], 0)

base = 0x8000
memory = bytearray(0x10000)
memory[base:base + len(data)] = data

writes = []
reads = []


def read_port(port):
    port &= 0xFF
    reads.append(port)
    if port == 0xF8:
        return sdi_status_value
    if port == 0xF9:
        return sdi_data_in_value
    if port == 0xFA:
        return aux_status_value
    if port == 0xFC:
        return kbd_data_in_value
    return 0xFF


def write_port(port, value):
    port &= 0xFF
    writes.append((port, value))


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
video = memory[0xCC00:0xD000]
sys.stdout.write(
    str(hl) + "|" + ",".join(f"{p}:{v}" for p, v in writes) + "|" + ",".join(str(r) for r in reads)
    + "|" + video.hex()
)
PY
}

cp "$ROOT_DIR/src/rt/sol20/sol20.h" "$ROOT_DIR/src/rt/sol20/sol20.c" .
"$RCC" --target=z80 --format=coff sol20.c >/dev/null

# sol20_sdi_putc(c) busy-waits on SOL20_SDI_TBRE (status bit 7), then issues exactly one OUT to
# the SDI data port ($F9) with that byte - nothing else observable.
cat >putc_main.c <<'EOF'
#include "sol20.h"
int main() {
    sol20_sdi_putc('A');
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff putc_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=putc.flat build/putc_main.o build/sol20.o

result="$(run_z80 "$PWD/putc.flat" 0x80)" || { echo "FAIL sol20_sdi_putc: $result"; fail=1; }
IFS='|' read -r _ writes _ _ <<<"$result"
python3 - "$writes" <<'PY' || fail=1
import sys
writes = sys.argv[1]
assert writes == "249:65", f"expected exactly one write (249:65), got {writes!r}"
print("PASS sol20_sdi_putc_writes_one_byte_to_data_port")
PY

# sol20_sdi_puts(s) writes s's own bytes to the SDI data port in order, one sol20_sdi_putc() call
# at a time, with no newline translation.
cat >puts_main.c <<'EOF'
#include "sol20.h"
int main() {
    sol20_sdi_puts("HI\r\n");
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff puts_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=puts.flat build/puts_main.o build/sol20.o

result="$(run_z80 "$PWD/puts.flat" 0x80)" || { echo "FAIL sol20_sdi_puts: $result"; fail=1; }
IFS='|' read -r _ writes _ _ <<<"$result"
python3 - "$writes" <<'PY' || fail=1
import sys
writes = sys.argv[1]
expected = ",".join(f"249:{b}" for b in b"HI\r\n")
assert writes == expected, f"expected {expected!r}, got {writes!r}"
print("PASS sol20_sdi_puts_writes_string_in_order")
PY

# sol20_sdi_getc() busy-waits on SOL20_SDI_DR (status bit 6), then returns exactly the byte read
# from the SDI data port ($F9), with no other port touched besides the status poll.
cat >getc_main.c <<'EOF'
#include "sol20.h"
int main() {
    return sol20_sdi_getc();
}
EOF
"$RCC" --target=z80 --format=coff getc_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=getc.flat build/getc_main.o build/sol20.o

result="$(run_z80 "$PWD/getc.flat" 0x40 90)" || { echo "FAIL sol20_sdi_getc: $result"; fail=1; }
IFS='|' read -r hl writes reads _ <<<"$result"
python3 - "$hl" "$writes" "$reads" <<'PY' || fail=1
import sys
hl = int(sys.argv[1])
writes = sys.argv[2]
reads = sys.argv[3].split(",")
assert hl == 90, f"expected sol20_sdi_getc() == 90, got {hl}"
assert writes == "", f"expected no writes, got {writes!r}"
assert "248" in reads, "expected a status-port ($F8) poll before the data-port read"
assert "249" in reads, "expected a data-port ($F9) read"
print("PASS sol20_sdi_getc_returns_byte_from_data_port")
PY

# sol20_kbd_getc() busy-waits on SOL20_AUX_KBD_READY (status bit 0, active low), then returns
# exactly the byte read from the keyboard data port ($FC), masked to bits 0-6.
cat >kbd_main.c <<'EOF'
#include "sol20.h"
int main() {
    return sol20_kbd_getc();
}
EOF
"$RCC" --target=z80 --format=coff kbd_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=kbd.flat build/kbd_main.o build/sol20.o

# Aux status $00 (bit 0 clear - active low - means "key ready"); keyboard data port returns
# 0xC1 ('A' with the undecoded bit 7 special-key flag set), which sol20_kbd_getc() must mask off.
result="$(run_z80 "$PWD/kbd.flat" 0x80 0 0x00 0xC1)" || { echo "FAIL sol20_kbd_getc: $result"; fail=1; }
IFS='|' read -r hl _ reads _ <<<"$result"
python3 - "$hl" "$reads" <<'PY' || fail=1
import sys
hl = int(sys.argv[1])
reads = sys.argv[2].split(",")
assert hl == 65, f"expected sol20_kbd_getc() == 65 ('A', bit 7 masked off), got {hl}"
assert "250" in reads, "expected an auxiliary-status-port ($FA) poll before the keyboard read"
assert "252" in reads, "expected a keyboard-data-port ($FC) read"
print("PASS sol20_kbd_getc_masks_special_key_bit")
PY

# sol20_cls() fills the whole 64x16 Display RAM with spaces (ASCII 32) and nothing else - no
# port touched at all.
cat >cls_main.c <<'EOF'
#include "sol20.h"
int main() {
    sol20_cls();
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff cls_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=cls.flat build/cls_main.o build/sol20.o

result="$(run_z80 "$PWD/cls.flat" 0x80)" || { echo "FAIL sol20_cls: $result"; fail=1; }
IFS='|' read -r _ writes _ video <<<"$result"
python3 - "$writes" "$video" <<'PY' || fail=1
import sys
writes = sys.argv[1]
video = bytes.fromhex(sys.argv[2])
assert writes == "", f"expected no port writes, got {writes!r}"
assert video == b" " * 1024, "expected every one of Display RAM's 1024 bytes to read as a space"
print("PASS sol20_cls_clears_display_ram")
PY

# sol20_putchar() writes each character of a string at the cursor, left to right, starting at
# Display RAM's own first row/column, with no other byte of Display RAM touched.
cat >putchar_main.c <<'EOF'
#include "sol20.h"
int main() {
    sol20_cls();
    sol20_print("HI");
    return 0;
}
EOF
"$RCC" --target=z80 --format=coff putchar_main.c >/dev/null
"$RCC" --link --target=z80 --format=raw --out=putchar.flat build/putchar_main.o build/sol20.o

result="$(run_z80 "$PWD/putchar.flat" 0x80)" || { echo "FAIL sol20_putchar: $result"; fail=1; }
IFS='|' read -r _ _ _ video <<<"$result"
python3 - "$video" <<'PY' || fail=1
import sys
video = bytes.fromhex(sys.argv[1])
assert video[0:2] == b"HI", f"expected 'HI' at Display RAM's first two bytes, got {video[0:2]!r}"
assert video[2:] == b" " * 1022, "expected every other byte of Display RAM to still read as a space"
print("PASS sol20_putchar_writes_to_display_ram")
PY

exit $fail
