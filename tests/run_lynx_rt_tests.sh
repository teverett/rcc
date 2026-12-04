#!/usr/bin/env bash
# Exercises src/rt/lynx/lynx.c's public functions for real under a real, independent Z80 core
# (`z80-python`, same package tests/run_mtx_rt_tests.sh uses) - lynx.c reaches hardware entirely
# through IN/OUT, the same shape those harnesses already cover, so this reuses their
# synthetic-hardware approach rather than inventing a new one. Port numbers come from
# src/rt/lynx/lynx.h's own header comment (taken from MAME's own machine driver,
# src/mame/camputers/camplynx.cpp, since there is no Camputers-published technical reference
# bundled with this project to cross-check them against).
#
# Usage: tests/run_lynx_rt_tests.sh [path/to/rcc]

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

run_z80() {
    # $1 = .flat path (linked at $6000), $2 = comma-separated "line:value" sense bytes for
    # read_port's own keyboard-line decode (default: every line reads $FF)
    # prints "CRTC=<reg>:<val>,...|SOUND=<val>,...|WRITES=<port>:<value>,..."
    python3 - "$1" "${2:-}" <<'PY'
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()
base = 0x6000
sense = {}
if len(sys.argv) > 2 and sys.argv[2]:
    for pair in sys.argv[2].split(","):
        line, value = pair.split(":")
        sense[int(line)] = int(value)

memory = bytearray(0x10000)
memory[base:base + len(data)] = data

crtc_selected = [None]
crtc_regs = {}
sound_writes = []
writes = []


def read_port(port):
    port &= 0xFFFF
    # $86/$87 mirror across the whole upper address byte (MAME's own lynx48k_io installs both
    # with .mirror(0xff00)) - the same "A rides along on the upper byte" Z80 quirk every IN
    # A,(n)/OUT (n),A instruction has, so only the low byte is ever real here.
    if port & 0xFF == 0x86:
        return 0xFF
    if port & 0xFF == 0x87:
        return crtc_regs.get(crtc_selected[0], 0xFF)
    # LINE0-LINE9 mirror only their own upper nibble (.mirror(0xf000)) - bits 8-11 pick the line.
    if port & 0xFF == 0x80:
        line = (port >> 8) & 0xF
        return sense.get(line, 0xFF)
    return 0xFF


def write_port(port, value):
    port &= 0xFFFF
    writes.append((port & 0xFF, value))
    if port & 0xFF == 0x86:
        crtc_selected[0] = value
    elif port & 0xFF == 0x87:
        crtc_regs[crtc_selected[0]] = value
    elif port & 0xFF == 0x84:
        sound_writes.append(value)


cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=read_port, write_port=write_port)
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")

crtc_str = ",".join(f"{r}:{v}" for r, v in sorted(crtc_regs.items()))
sound_str = ",".join(str(v) for v in sound_writes)
writes_str = ",".join(f"{p}:{v}" for p, v in writes)
sys.stdout.write(crtc_str + "|" + sound_str + "|" + writes_str)
PY
}

# lynx_crtc_write_reg(14, 201) selects register 14 on the address port ($86), then writes 201 on
# the data port ($87) - two ordered writes, nothing else.
cat >reg_main.c <<'EOF'
#include "lynx.h"
int main() {
    lynx_crtc_write_reg(14, 201);
    return 0;
}
EOF
cp "$ROOT_DIR/src/rt/lynx/lynx.h" "$ROOT_DIR/src/rt/lynx/lynx.c" .
"$RCC" --target=z80-lynx --format=coff lynx.c >/dev/null
"$RCC" --target=z80-lynx --format=coff reg_main.c >/dev/null
"$RCC" --link --target=z80-lynx --format=raw --out=reg.flat build/reg_main.o build/lynx.o
result="$(run_z80 "$PWD/reg.flat")" || { echo "FAIL lynx_crtc_write_reg: $result"; fail=1; }
IFS='|' read -r _ _ writes <<<"$result"
if [ "$writes" != "134:14,135:201" ]; then
    echo "FAIL lynx_crtc_write_reg: writes were '$writes', expected '134:14,135:201' (register 14 on \$86, then 201 on \$87)"
    fail=1
else
    echo "PASS lynx_crtc_write_reg selects then writes the data port in order"
fi

# lynx_crtc_read_reg(5) should select register 5 on the address port ($86), then read it back
# from the data port ($87); the exported value (via lynx_sound_write()) should be whatever that
# register currently holds.
cat >readreg_main.c <<'EOF'
#include "lynx.h"
int main() {
    unsigned char v;
    lynx_crtc_write_reg(5, 77);
    v = lynx_crtc_read_reg(5);
    lynx_sound_write(v);
    return 0;
}
EOF
"$RCC" --target=z80-lynx --format=coff readreg_main.c >/dev/null
"$RCC" --link --target=z80-lynx --format=raw --out=readreg.flat build/readreg_main.o build/lynx.o
result="$(run_z80 "$PWD/readreg.flat")" || { echo "FAIL lynx_crtc_read_reg: $result"; fail=1; }
IFS='|' read -r _ sound _ <<<"$result"
if [ "$sound" != "77" ]; then
    echo "FAIL lynx_crtc_read_reg: exported '$sound', expected '77' (register 5's own just-written value)"
    fail=1
else
    echo "PASS lynx_crtc_read_reg selects then reads back the data port"
fi

# lynx_kbd_line(0) and lynx_kbd_line(5) must each put the requested line number on the upper
# address byte (B) and $80 on the lower (C), per the port decode lynx.h's own header comment
# documents, and return each line's raw sense byte unchanged.
cat >kbd_main.c <<'EOF'
#include "lynx.h"
int main() {
    lynx_sound_write(lynx_kbd_line(0));
    lynx_sound_write(lynx_kbd_line(5));
    return 0;
}
EOF
"$RCC" --target=z80-lynx --format=coff kbd_main.c >/dev/null
"$RCC" --link --target=z80-lynx --format=raw --out=kbd.flat build/kbd_main.o build/lynx.o
result="$(run_z80 "$PWD/kbd.flat" "0:210,5:33")" || { echo "FAIL lynx_kbd_line: $result"; fail=1; }
IFS='|' read -r _ sound _ <<<"$result"
if [ "$sound" != "210,33" ]; then
    echo "FAIL lynx_kbd_line: exported '$sound', expected '210,33' (line 0's then line 5's own raw sense byte)"
    fail=1
else
    echo "PASS lynx_kbd_line reads each line's own port (\$080/\$580) raw and undecoded"
fi

# lynx_sound_write() writes exactly one byte to the DAC's own port ($84), nothing else.
cat >sound_main.c <<'EOF'
#include "lynx.h"
int main() {
    lynx_sound_write(42);
    return 0;
}
EOF
"$RCC" --target=z80-lynx --format=coff sound_main.c >/dev/null
"$RCC" --link --target=z80-lynx --format=raw --out=sound.flat build/sound_main.o build/lynx.o
result="$(run_z80 "$PWD/sound.flat")" || { echo "FAIL lynx_sound_write: $result"; fail=1; }
IFS='|' read -r _ _ writes <<<"$result"
if [ "$writes" != "132:42" ]; then
    echo "FAIL lynx_sound_write: writes were '$writes', expected '132:42'"
    fail=1
else
    echo "PASS lynx_sound_write writes the DAC's own port"
fi

if [ "$fail" -ne 0 ]; then
    echo "lynx rt tests FAILED" >&2
    exit 1
fi
echo "all lynx rt tests passed"
