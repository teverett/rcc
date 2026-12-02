#!/usr/bin/env bash
# Exercises src/rt/altair/altair.c's public functions on two independent cores:
#
# - open-simh's `altair` simulator (a real Intel 8080 core plus its own 88-2SIO model): port A's
#   data register is wired to the simulator's console, so bytes the program writes appear on
#   its stdout and bytes fed to its stdin arrive at the data port; its SR register drives the
#   front panel's sense switches at port $FF.
# - z80-python (object-code compatible with the 8080 - see I8080Assembler.h's own header
#   comment) with `read_port`/`write_port` callbacks standing in for the 2SIO, for exact
#   port-level checks open-simh can't make: control-register writes, error bits, the
#   status-then-data read order, and port B ($12/$13), which open-simh doesn't model as a
#   second ACIA.
#
# `OUT (n),A`/`IN A,(n)` put A on the address bus's upper byte too, so every z80-python
# callback masks its `port` argument down to 8 bits.
#
# Usage: tests/run_altair_rt_tests.sh [path/to/rcc]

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
if ! command -v altair >/dev/null 2>&1; then
    echo "open-simh's 'altair' simulator not found on PATH (e.g. 'brew install open-simh')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"

fail=0

cp "$ROOT_DIR/src/rt/altair/altair.h" "$ROOT_DIR/src/rt/altair/altair.c" .
"$RCC" --target=8080 --format=coff altair.c >/dev/null

# build NAME: compiles NAME.c (already written) and links it with altair.o into NAME.flat.
build() {
    "$RCC" --target=8080 --format=coff "$1.c" >/dev/null
    "$RCC" --link --target=8080 --format=raw --out="$1.flat" "build/$1.o" build/altair.o
}

# run_simh IMAGE SR STDIN: prints "HL|<hex of console output>". The program's output is
# whatever the console printed apart from the simulator's own banner/command lines, which
# never contain a carriage return or a byte from the expected strings' marker prefix "@".
run_simh() {
    python3 - "$1" "$2" "$3" <<'PY'
import re, subprocess, sys
image, sr, stdin = sys.argv[1], int(sys.argv[2], 0), sys.argv[3].encode()
data = open(image, "rb").read()
base, halt = 0x0100, 0x0109
lines = ["set cpu 8080", "set cpu itrap", "d sr %o" % sr]
lines += ["d %o %o" % (base + i, b) for i, b in enumerate(data)]
lines += ["d pc %o" % base, "break %o" % halt, "step 5000000", "ex pc", "ex hl", "exit"]
open("run.sim", "w").write("\n".join(lines) + "\n")
out = subprocess.run(["altair", "run.sim"], input=stdin, capture_output=True, timeout=120).stdout
pc = re.search(rb"^PC:\s+([0-7]+)", out, re.M)
hl = re.search(rb"^HL:\s+([0-7]+)", out, re.M)
if pc is None or hl is None or int(pc.group(1), 8) != halt:
    sys.exit("simulator never reached the halt loop:\n" + out.decode(errors="replace"))
console = b"".join(re.findall(rb"@[^@\n]*\r\n", out))
sys.stdout.write("%d|%s" % (int(hl.group(1), 8), console.hex()))
PY
}

# run_z80 IMAGE STATUS_A DATA_A STATUS_B DATA_B: prints "HL|port:value,...|port,...", the
# writes and reads in order. Status/data reads return the fixed values given.
run_z80() {
    python3 - "$@" <<'PY'
import sys
from z80_python import Z80CPU

data = open(sys.argv[1], "rb").read()
values = {0x10: int(sys.argv[2], 0), 0x11: int(sys.argv[3], 0),
          0x12: int(sys.argv[4], 0), 0x13: int(sys.argv[5], 0)}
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

# --- open-simh altair: real 8080 core and 2SIO console -------------------------------------

cat >puts_main.c <<'EOF'
#include "altair.h"
int main() {
    altair_puts("@ALTAIR PUTS\r\n");
    return 0;
}
EOF
build puts_main
result="$(run_simh puts_main.flat 0 "")" || { echo "FAIL simh_puts: $result"; fail=1; }
check simh_altair_puts_writes_console "$result" '
assert bytes.fromhex(r[1]) == b"@ALTAIR PUTS\r\n", bytes.fromhex(r[1])'

cat >putc_main.c <<'EOF'
#include "altair.h"
int main() {
    unsigned char i;
    altair_putc('@');
    for (i = 0; i < 3; i = i + 1) {
        altair_putc('A' + i);
    }
    altair_putc(13);
    altair_putc(10);
    return 0;
}
EOF
build putc_main
result="$(run_simh putc_main.flat 0 "")" || { echo "FAIL simh_putc: $result"; fail=1; }
check simh_altair_putc_writes_each_byte "$result" '
assert bytes.fromhex(r[1]) == b"@ABC\r\n", bytes.fromhex(r[1])'

cat >init_main.c <<'EOF'
#include "altair.h"
int main() {
    altair_sio_init(ALTAIR_SIO_MODE_DEFAULT);
    altair_puts("@AFTER INIT\r\n");
    return 0;
}
EOF
build init_main
result="$(run_simh init_main.flat 0 "")" || { echo "FAIL simh_init: $result"; fail=1; }
check simh_altair_sio_init_leaves_console_usable "$result" '
assert bytes.fromhex(r[1]) == b"@AFTER INIT\r\n", bytes.fromhex(r[1])'

cat >getc_main.c <<'EOF'
#include "altair.h"
int main() {
    return altair_getc();
}
EOF
build getc_main
result="$(run_simh getc_main.flat 0 "Z")" || { echo "FAIL simh_getc: $result"; fail=1; }
check simh_altair_getc_returns_typed_byte "$result" '
assert int(r[0]) == ord("Z"), r[0]'

cat >getc2_main.c <<'EOF'
#include "altair.h"
int main() {
    unsigned char a;
    unsigned char b;
    a = altair_getc();
    b = altair_getc();
    return (a << 8) | b;
}
EOF
build getc2_main
result="$(run_simh getc2_main.flat 0 "xy")" || { echo "FAIL simh_getc2: $result"; fail=1; }
check simh_altair_getc_returns_bytes_in_order "$result" '
assert int(r[0]) == (ord("x") << 8) | ord("y"), hex(int(r[0]))'

cat >kbhit_main.c <<'EOF'
#include "altair.h"
int main() {
    while (!altair_kbhit()) {
    }
    return altair_getc();
}
EOF
build kbhit_main
result="$(run_simh kbhit_main.flat 0 "K")" || { echo "FAIL simh_kbhit: $result"; fail=1; }
check simh_altair_kbhit_sees_typed_byte "$result" '
assert int(r[0]) == ord("K"), r[0]'

cat >kbhit_idle_main.c <<'EOF'
#include "altair.h"
int main() {
    return altair_kbhit();
}
EOF
build kbhit_idle_main
result="$(run_simh kbhit_idle_main.flat 0 "")" || { echo "FAIL simh_kbhit_idle: $result"; fail=1; }
check simh_altair_kbhit_zero_without_input "$result" '
assert int(r[0]) == 0, r[0]'

cat >switches_main.c <<'EOF'
#include "altair.h"
int main() {
    return altair_sense_switches();
}
EOF
build switches_main
result="$(run_simh switches_main.flat 0x12AB "")" || { echo "FAIL simh_switches: $result"; fail=1; }
check simh_altair_sense_switches_read_a8_a15 "$result" '
assert int(r[0]) == 0x12, hex(int(r[0]))'
result="$(run_simh switches_main.flat 0xA500 "")" || { echo "FAIL simh_switches2: $result"; fail=1; }
check simh_altair_sense_switches_all_bits "$result" '
assert int(r[0]) == 0xA5, hex(int(r[0]))'

# --- z80-python: exact port-level behavior --------------------------------------------------

cat >zinit_main.c <<'EOF'
#include "altair.h"
int main() {
    altair_sio_init(ALTAIR_SIO_MODE_DEFAULT);
    return 0;
}
EOF
build zinit_main
result="$(run_z80 zinit_main.flat 0x02 0 0x02 0)" || { echo "FAIL sio_init: $result"; fail=1; }
check altair_sio_init_resets_then_writes_mode "$result" '
assert r[1] == "16:3,16:17", r[1]'

cat >zinit2_main.c <<'EOF'
#include "altair.h"
int main() {
    altair_sio_init(ALTAIR_SIO_DIV64 | ALTAIR_SIO_8E1 | ALTAIR_SIO_RX_INT);
    return 0;
}
EOF
build zinit2_main
result="$(run_z80 zinit2_main.flat 0x02 0 0x02 0)" || { echo "FAIL sio_init2: $result"; fail=1; }
check altair_sio_init_combines_mode_fields "$result" '
assert r[1] == "16:3,16:154", r[1]'

cat >zcontrol_main.c <<'EOF'
#include "altair.h"
int main() {
    altair_sio_control(ALTAIR_SIO_TX_BREAK | ALTAIR_SIO_8N1 | ALTAIR_SIO_DIV16);
    altair_sio_control(ALTAIR_SIO_MASTER_RESET);
    return 0;
}
EOF
build zcontrol_main
result="$(run_z80 zcontrol_main.flat 0x02 0 0x02 0)" || { echo "FAIL sio_control: $result"; fail=1; }
check altair_sio_control_writes_byte_unchanged "$result" '
assert r[1] == "16:117,16:3", r[1]
assert r[2] == "", r[2]'

cat >zerrors_main.c <<'EOF'
#include "altair.h"
int main() {
    return altair_sio_errors();
}
EOF
build zerrors_main
result="$(run_z80 zerrors_main.flat 0xFF 0 0 0)" || { echo "FAIL sio_errors: $result"; fail=1; }
check altair_sio_errors_masks_fe_ovrn_pe "$result" '
assert int(r[0]) == 0x70, hex(int(r[0]))'
result="$(run_z80 zerrors_main.flat 0x23 0 0 0)" || { echo "FAIL sio_errors2: $result"; fail=1; }
check altair_sio_errors_reports_overrun_only "$result" '
assert int(r[0]) == 0x20, hex(int(r[0]))'

cat >zclear_main.c <<'EOF'
#include "altair.h"
int main() {
    return altair_sio_clear_errors();
}
EOF
build zclear_main
result="$(run_z80 zclear_main.flat 0x55 0x41 0 0)" || { echo "FAIL sio_clear_errors: $result"; fail=1; }
check altair_sio_clear_errors_reads_status_then_data "$result" '
assert int(r[0]) == 0x55, hex(int(r[0]))
assert r[2] == "16,17", r[2]
assert r[1] == "", r[1]'

cat >zputc_main.c <<'EOF'
#include "altair.h"
int main() {
    altair_putc('A');
    return 0;
}
EOF
build zputc_main
result="$(run_z80 zputc_main.flat 0x02 0 0 0)" || { echo "FAIL putc: $result"; fail=1; }
check altair_putc_uses_port_a_only "$result" '
assert r[1] == "17:65", r[1]
assert set(r[2].split(",")) == {"16"}, r[2]'

cat >zb_init_main.c <<'EOF'
#include "altair.h"
int main() {
    altair_sio_b_init(ALTAIR_SIO_MODE_DEFAULT);
    altair_sio_b_control(ALTAIR_SIO_RTS_HIGH | ALTAIR_SIO_7O1 | ALTAIR_SIO_DIV1);
    return 0;
}
EOF
build zb_init_main
result="$(run_z80 zb_init_main.flat 0 0 0x02 0)" || { echo "FAIL sio_b_init: $result"; fail=1; }
check altair_sio_b_init_and_control_write_port_b "$result" '
assert r[1] == "18:3,18:17,18:76", r[1]'

cat >zb_puts_main.c <<'EOF'
#include "altair.h"
int main() {
    altair_sio_b_puts("HI\r\n");
    altair_sio_b_putc('!');
    return 0;
}
EOF
build zb_puts_main
result="$(run_z80 zb_puts_main.flat 0 0 0x02 0)" || { echo "FAIL sio_b_puts: $result"; fail=1; }
check altair_sio_b_puts_putc_write_port_b_data "$result" '
assert r[1] == ",".join("19:%d" % b for b in b"HI\r\n!"), r[1]
assert set(r[2].split(",")) == {"18"}, r[2]'

cat >zb_getc_main.c <<'EOF'
#include "altair.h"
int main() {
    return (altair_sio_b_kbhit() << 8) | altair_sio_b_getc();
}
EOF
build zb_getc_main
result="$(run_z80 zb_getc_main.flat 0 0 0x01 0x5A)" || { echo "FAIL sio_b_getc: $result"; fail=1; }
check altair_sio_b_getc_kbhit_read_port_b "$result" '
assert int(r[0]) == 0x15A, hex(int(r[0]))
assert "16" not in r[2].split(",") and "17" not in r[2].split(","), r[2]'

cat >zb_kbhit_main.c <<'EOF'
#include "altair.h"
int main() {
    return altair_sio_b_kbhit();
}
EOF
build zb_kbhit_main
result="$(run_z80 zb_kbhit_main.flat 0x01 0 0x02 0)" || { echo "FAIL sio_b_kbhit: $result"; fail=1; }
check altair_sio_b_kbhit_ignores_port_a "$result" '
assert int(r[0]) == 0, r[0]'

cat >zb_errors_main.c <<'EOF'
#include "altair.h"
int main() {
    return (altair_sio_b_errors() << 8) | altair_sio_b_clear_errors();
}
EOF
build zb_errors_main
result="$(run_z80 zb_errors_main.flat 0 0 0x53 0x41)" || { echo "FAIL sio_b_errors: $result"; fail=1; }
check altair_sio_b_errors_and_clear_errors_use_port_b "$result" '
assert int(r[0]) == 0x5053, hex(int(r[0]))
assert r[2] == "18,18,19", r[2]'

exit $fail
