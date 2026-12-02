#!/usr/bin/env bash
# Exercises src/rt/imsai/imsai.c's public functions on two independent cores:
#
# - z80-python (object-code compatible with the 8080 - see I8080Assembler.h's own header
#   comment) with `read_port`/`write_port` callbacks standing in for the SIO-2 and the front
#   panel, for exact port-level checks: every mode/command byte written to the 8251s, both
#   channels, the board control port and the inverted front-panel lights.
# - z80pack's `imsaisim` (a real Intel 8080 core plus its own IMSAI SIO-2 and front-panel
#   model), when found on PATH or named by $IMSAISIM: SIO-2 channel A is wired to the
#   simulator's console, so bytes the program writes appear on its stdout and bytes fed to its
#   stdin arrive at the data port; its `fp_port` setting drives the sense switches at port $FF.
#   imsaisim stops when the program writes $AA then $80 to its virtual hardware-control port
#   ($A0), which each of these programs does after its last output. Its 8251 model ignores
#   mode/command bytes, so these runs check that initialization leaves the console usable, not
#   the bytes themselves.
#
# `OUT (n),A`/`IN A,(n)` put A on the address bus's upper byte too, so every z80-python
# callback masks its `port` argument down to 8 bits.
#
# Usage: tests/run_imsai_rt_tests.sh [path/to/rcc]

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
if ! python3 -c "import z80_python" >/dev/null 2>&1; then
    echo "z80-python not found - install it (e.g. 'pip install z80-python')" >&2
    exit 1
fi
IMSAISIM="${IMSAISIM:-$(command -v imsaisim || true)}"

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"

fail=0

cp "$ROOT_DIR/src/rt/imsai/imsai.h" "$ROOT_DIR/src/rt/imsai/imsai.c" .
"$RCC" --target=8080 --format=coff imsai.c >/dev/null

# build NAME: compiles NAME.c (already written) and links it with imsai.o into NAME.flat.
build() {
    "$RCC" --target=8080 --format=coff "$1.c" >/dev/null
    "$RCC" --link --target=8080 --format=raw --out="$1.flat" "build/$1.o" build/imsai.o
}

# run_z80 IMAGE [PORT=VALUE ...]: prints "HL|port:value,...|port,...", the writes and reads in
# order. Reads of a port named on the command line return its value; others return $FF.
run_z80() {
    python3 - "$@" <<'PY'
import sys
from z80_python import Z80CPU

data = open(sys.argv[1], "rb").read()
values = {}
for arg in sys.argv[2:]:
    port, value = arg.split("=")
    values[int(port, 0)] = int(value, 0)
memory = bytearray(0x10000)
memory[0x0100:0x0100 + len(data)] = data
writes, reads = [], []


def read_port(port):
    port &= 0xFF
    reads.append(port)
    return values.get(port, 0xFF)


def write_port(port, value):
    writes.append((port & 0xFF, value))


cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=read_port, write_port=write_port)
cpu.pc = 0x0100
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")
hl = (cpu.h << 8) | cpu.l
sys.stdout.write("%d|%s|%s" % (hl, ",".join("%d:%d" % w for w in writes), ",".join(map(str, reads))))
PY
}

# run_sim IMAGE FP_PORT STDIN: runs IMAGE on imsaisim and prints the hex of every
# "@...\r\n" line the program wrote to the console (the simulator's own banner and messages
# never contain one).
run_sim() {
    python3 - "$IMSAISIM" "$@" <<'PY'
import re, subprocess, sys
sim, image, fp_port, stdin = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4].encode()
with open("sim.conf", "w") as f:
    f.write("sio1a_upper_case 0\nsio1a_strip_parity 0\nsio1a_drop_nulls 0\n"
            "sio1a_baud_rate 0\nfp_port %s\n[MEMORY 1]\nram 0,256\n" % fp_port)
with open("image.mos", "wb") as f:
    f.write(b"\xff\x00\x01" + open(image, "rb").read())
out = subprocess.run([sim, "-8", "-c", "sim.conf", "-x", "image.mos"], input=stdin,
                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60).stdout
if b"System halted" not in out:
    sys.exit("simulator never reached the exit port:\n" + out.decode(errors="replace"))
sys.stdout.write(b"".join(re.findall(rb"@[^@\n]*\r\n", out)).hex())
PY
}

# check NAME RESULT PYTHON-ASSERTIONS: RESULT is split on "|" into `r`; prints PASS/FAIL.
check() {
    python3 - "$1" "$2" "$3" <<'PY' || fail=1
import sys
name, result, code = sys.argv[1], sys.argv[2], sys.argv[3]
r = result.split("|")
try:
    exec(code)
except AssertionError as e:
    sys.exit("FAIL %s: %s (result %r)" % (name, e, result))
print("PASS " + name)
PY
}

# --- z80-python: exact port-level behavior --------------------------------------------------

cat >putc_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_putc('A');
    return 0;
}
EOF
build putc_main
result="$(run_z80 putc_main.flat 3=1)" || { echo "FAIL putc: $result"; fail=1; }
check imsai_putc_writes_one_byte_to_data_port "$result" '
assert r[1] == "2:65", r[1]'

cat >puts_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_puts("HI\r\n");
    return 0;
}
EOF
build puts_main
result="$(run_z80 puts_main.flat 3=1)" || { echo "FAIL puts: $result"; fail=1; }
check imsai_puts_writes_string_in_order "$result" '
assert r[1] == ",".join("2:%d" % b for b in b"HI\r\n"), r[1]'

cat >getc_main.c <<'EOF'
#include "imsai.h"
int main() {
    return imsai_getc();
}
EOF
build getc_main
result="$(run_z80 getc_main.flat 3=2 2=90)" || { echo "FAIL getc: $result"; fail=1; }
check imsai_getc_returns_byte_from_data_port "$result" '
assert int(r[0]) == 90, r[0]
assert r[1] == "", r[1]
assert r[2] == "3,2", r[2]'

cat >kbhit_main.c <<'EOF'
#include "imsai.h"
int main() {
    return imsai_kbhit();
}
EOF
build kbhit_main
result="$(run_z80 kbhit_main.flat 3=0xFD)" || { echo "FAIL kbhit_idle: $result"; fail=1; }
check imsai_kbhit_zero_without_rxrdy "$result" '
assert int(r[0]) == 0, r[0]
assert r[2] == "3", r[2]'
result="$(run_z80 kbhit_main.flat 3=0x02)" || { echo "FAIL kbhit: $result"; fail=1; }
check imsai_kbhit_nonzero_with_rxrdy "$result" '
assert int(r[0]) != 0, r[0]
assert r[2] == "3", r[2]'

cat >reset_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_reset();
    return 0;
}
EOF
build reset_main
result="$(run_z80 reset_main.flat)" || { echo "FAIL reset: $result"; fail=1; }
check imsai_sio_reset_writes_three_zeros_then_internal_reset "$result" '
assert r[1] == "3:0,3:0,3:0,3:64", r[1]'

cat >init_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_init(IMSAI_SIO_MODE_DEFAULT, IMSAI_SIO_COMMAND_DEFAULT);
    return 0;
}
EOF
build init_main
result="$(run_z80 init_main.flat)" || { echo "FAIL init: $result"; fail=1; }
check imsai_sio_init_default_matches_sio2_manual_sample "$result" '
assert r[1] == "3:0,3:0,3:0,3:64,3:202,3:39", r[1]'

cat >init2_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_init(IMSAI_SIO_X16 | IMSAI_SIO_BITS8 | IMSAI_SIO_PARITY_EVEN | IMSAI_SIO_STOP1,
                   IMSAI_SIO_TXEN | IMSAI_SIO_RXEN);
    return 0;
}
EOF
build init2_main
result="$(run_z80 init2_main.flat)" || { echo "FAIL init2: $result"; fail=1; }
check imsai_sio_init_or_s_mode_fields "$result" '
assert r[1] == "3:0,3:0,3:0,3:64,3:126,3:5", r[1]'

cat >control_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_control(0x5A);
    imsai_sio_command(IMSAI_SIO_SBRK | IMSAI_SIO_TXEN);
    return 0;
}
EOF
build control_main
result="$(run_z80 control_main.flat)" || { echo "FAIL control: $result"; fail=1; }
check imsai_sio_control_and_command_write_port_3_unchanged "$result" '
assert r[1] == "3:90,3:9", r[1]'

cat >clear_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_command(IMSAI_SIO_COMMAND_DEFAULT);
    imsai_sio_clear_errors();
    return 0;
}
EOF
build clear_main
result="$(run_z80 clear_main.flat)" || { echo "FAIL clear: $result"; fail=1; }
check imsai_sio_clear_errors_repeats_last_command_with_er "$result" '
assert r[1] == "3:39,3:55", r[1]'

cat >clear2_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_init(IMSAI_SIO_MODE_DEFAULT, IMSAI_SIO_TXEN | IMSAI_SIO_RXEN);
    imsai_sio_clear_errors();
    return 0;
}
EOF
build clear2_main
result="$(run_z80 clear2_main.flat)" || { echo "FAIL clear2: $result"; fail=1; }
check imsai_sio_clear_errors_uses_command_from_init "$result" '
assert r[1].endswith("3:5,3:21"), r[1]'

cat >errors_main.c <<'EOF'
#include "imsai.h"
int main() {
    return imsai_sio_errors();
}
EOF
build errors_main
result="$(run_z80 errors_main.flat 3=0xFF)" || { echo "FAIL errors: $result"; fail=1; }
check imsai_sio_errors_masks_pe_oe_fe "$result" '
assert int(r[0]) == 0x38, hex(int(r[0]))'
result="$(run_z80 errors_main.flat 3=0xC7)" || { echo "FAIL errors2: $result"; fail=1; }
check imsai_sio_errors_zero_when_clean "$result" '
assert int(r[0]) == 0, hex(int(r[0]))'

cat >b_io_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_b_puts("OK");
    imsai_sio_b_putc('!');
    return imsai_sio_b_getc();
}
EOF
build b_io_main
result="$(run_z80 b_io_main.flat 5=3 4=77 3=0)" || { echo "FAIL b_io: $result"; fail=1; }
check imsai_sio_b_io_uses_ports_4_and_5 "$result" '
assert int(r[0]) == 77, r[0]
assert r[1] == "4:79,4:75,4:33", r[1]
assert set(r[2].split(",")) == {"4", "5"}, r[2]'

cat >b_init_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_b_init(IMSAI_SIO_MODE_DEFAULT, IMSAI_SIO_COMMAND_DEFAULT);
    imsai_sio_b_clear_errors();
    imsai_sio_b_control(1);
    return imsai_sio_b_errors();
}
EOF
build b_init_main
result="$(run_z80 b_init_main.flat 5=0x29)" || { echo "FAIL b_init: $result"; fail=1; }
check imsai_sio_b_init_clear_errors_and_errors "$result" '
assert r[1] == "5:0,5:0,5:0,5:64,5:202,5:39,5:55,5:1", r[1]
assert int(r[0]) == 0x28, hex(int(r[0]))'

cat >b_kbhit_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_b_write_data(imsai_sio_b_read_data());
    return imsai_sio_b_kbhit();
}
EOF
build b_kbhit_main
result="$(run_z80 b_kbhit_main.flat 5=2 4=0x81)" || { echo "FAIL b_kbhit: $result"; fail=1; }
check imsai_sio_b_raw_data_and_kbhit "$result" '
assert int(r[0]) != 0, r[0]
assert r[1] == "4:129", r[1]
assert r[2] == "4,5", r[2]'

cat >board_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_sio_board_control(IMSAI_SIO_BOARD_INT_A | IMSAI_SIO_BOARD_INT_B);
    imsai_sio_board_control(0);
    return imsai_sio_board_status();
}
EOF
build board_main
result="$(run_z80 board_main.flat 8=0xBB)" || { echo "FAIL board: $result"; fail=1; }
check imsai_sio_board_control_and_status_use_port_8 "$result" '
assert r[1] == "8:17,8:0", r[1]
assert int(r[0]) == 0xBB and r[2] == "8", r'

cat >lights_main.c <<'EOF'
#include "imsai.h"
int main() {
    imsai_set_lights(0x81);
    imsai_set_lights(0);
    imsai_set_lights(0xFF);
    return 0;
}
EOF
build lights_main
result="$(run_z80 lights_main.flat)" || { echo "FAIL lights: $result"; fail=1; }
check imsai_set_lights_writes_inverted_pattern_to_port_ff "$result" '
assert r[1] == "255:126,255:255,255:0", r[1]'

cat >switches_main.c <<'EOF'
#include "imsai.h"
int main() {
    return imsai_sense_switches();
}
EOF
build switches_main
result="$(run_z80 switches_main.flat 255=0xA5)" || { echo "FAIL switches: $result"; fail=1; }
check imsai_sense_switches_read_port_ff "$result" '
assert int(r[0]) == 0xA5 and r[2] == "255", r'

# --- imsaisim: real 8080 core, SIO-2 console and front panel --------------------------------

if [ -z "$IMSAISIM" ]; then
    echo "SKIP imsaisim tests: z80pack's imsaisim not found on PATH (set IMSAISIM to its path)"
    exit $fail
fi

cat >simexit.h <<'EOF'
void sim_exit() {
    asm {
        mvi a, 170
        out 160
        mvi a, 128
        out 160
    }
}
EOF

cat >sim_puts_main.c <<'EOF'
#include "imsai.h"
#include "simexit.h"
int main() {
    imsai_sio_init(IMSAI_SIO_X16 | IMSAI_SIO_BITS8 | IMSAI_SIO_STOP1, IMSAI_SIO_COMMAND_DEFAULT);
    imsai_puts("@IMSAI PUTS\r\n");
    sim_exit();
    return 0;
}
EOF
build sim_puts_main
result="$(run_sim sim_puts_main.flat 0 "")" || { echo "FAIL sim_puts: $result"; fail=1; }
check sim_imsai_init_then_puts_writes_console "$result" '
assert bytes.fromhex(r[0]) == b"@IMSAI PUTS\r\n", bytes.fromhex(r[0])'

cat >sim_putc_main.c <<'EOF'
#include "imsai.h"
#include "simexit.h"
int main() {
    unsigned char i;
    imsai_putc('@');
    for (i = 0; i < 4; i = i + 1) {
        imsai_putc(0x80 + i);
    }
    imsai_putc(13);
    imsai_putc(10);
    sim_exit();
    return 0;
}
EOF
build sim_putc_main
result="$(run_sim sim_putc_main.flat 0 "")" || { echo "FAIL sim_putc: $result"; fail=1; }
check sim_imsai_putc_writes_8_bit_bytes "$result" '
assert bytes.fromhex(r[0]) == b"@\x80\x81\x82\x83\r\n", bytes.fromhex(r[0])'

cat >sim_getc_main.c <<'EOF'
#include "imsai.h"
#include "simexit.h"
int main() {
    unsigned char a;
    unsigned char b;
    a = imsai_getc();
    b = imsai_getc();
    imsai_putc('@');
    imsai_putc(b);
    imsai_putc(a);
    imsai_puts("\r\n");
    sim_exit();
    return 0;
}
EOF
build sim_getc_main
result="$(run_sim sim_getc_main.flat 0 "xy")" || { echo "FAIL sim_getc: $result"; fail=1; }
check sim_imsai_getc_returns_typed_bytes_in_order "$result" '
assert bytes.fromhex(r[0]) == b"@yx\r\n", bytes.fromhex(r[0])'

cat >sim_kbhit_main.c <<'EOF'
#include "imsai.h"
#include "simexit.h"
int main() {
    while (!imsai_kbhit()) {
    }
    imsai_putc('@');
    imsai_putc(imsai_sio_read_data());
    imsai_puts("\r\n");
    sim_exit();
    return 0;
}
EOF
build sim_kbhit_main
result="$(run_sim sim_kbhit_main.flat 0 "K")" || { echo "FAIL sim_kbhit: $result"; fail=1; }
check sim_imsai_kbhit_sees_typed_byte "$result" '
assert bytes.fromhex(r[0]) == b"@K\r\n", bytes.fromhex(r[0])'

cat >sim_switches_main.c <<'EOF'
#include "imsai.h"
#include "simexit.h"
int main() {
    unsigned char s;
    s = imsai_sense_switches();
    imsai_putc('@');
    imsai_putc('A' + (s >> 4));
    imsai_putc('A' + (s & 15));
    imsai_puts("\r\n");
    sim_exit();
    return 0;
}
EOF
build sim_switches_main
result="$(run_sim sim_switches_main.flat 5a "")" || { echo "FAIL sim_switches: $result"; fail=1; }
check sim_imsai_sense_switches_read_fp_port "$result" '
assert bytes.fromhex(r[0]) == b"@FK\r\n", bytes.fromhex(r[0])'
result="$(run_sim sim_switches_main.flat c3 "")" || { echo "FAIL sim_switches2: $result"; fail=1; }
check sim_imsai_sense_switches_all_bits "$result" '
assert bytes.fromhex(r[0]) == b"@MD\r\n", bytes.fromhex(r[0])'

cat >sim_board_main.c <<'EOF'
#include "imsai.h"
#include "simexit.h"
int main() {
    imsai_sio_board_control(0);
    imsai_set_lights(0x55);
    if ((imsai_sio_board_status() & 0x33) == 0x33) {
        imsai_puts("@ONES\r\n");
    } else {
        imsai_puts("@BAD\r\n");
    }
    sim_exit();
    return 0;
}
EOF
build sim_board_main
result="$(run_sim sim_board_main.flat 0 "")" || { echo "FAIL sim_board: $result"; fail=1; }
check sim_imsai_sio_board_status_fixed_bits_read_one "$result" '
assert bytes.fromhex(r[0]) == b"@ONES\r\n", bytes.fromhex(r[0])'

exit $fail
