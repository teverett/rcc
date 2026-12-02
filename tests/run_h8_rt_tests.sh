#!/usr/bin/env bash
# Exercises src/rt/h8/h8.c's public functions for real under a real,
# independent Z80 core (`z80-python`, same package tests/run_coleco_rt_tests.sh
# uses) standing in for the 8080 (object-code compatible - see
# src/codegen/i8080/I8080Assembler.h's own header comment). h8.c reaches
# hardware entirely through `IN`/`OUT` (the console UART is port-mapped,
# not memory-mapped - see h8.h's own header comment), so each test here
# supplies z80-python's own `read_port`/`write_port` callbacks instead of
# inspecting a plain memory array.
#
# One real Z80 hardware quirk this harness has to account for, same as
# run_coleco_rt_tests.sh: `OUT (n),A`/`IN A,(n)` put A/the port's own
# immediate on the address bus's own upper byte too, so every
# `write_port`/`read_port` callback here masks its own `port` argument
# down to 8 bits.
#
# Usage: tests/run_h8_rt_tests.sh [path/to/rcc]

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

# Common synthetic-hardware harness: LSR port ($ED) always reports whatever
# fixed bits the caller picks (so h8_putc()/h8_getc()'s own busy-wait never
# blocks), data port ($E8) reads return a fixed byte and every write to it
# is recorded in order - enough to check h8.c's own primitives directly
# without needing a model of a real 8250 at all.
run_z80() {
    # $1 = .flat path, $2 = LSR byte, $3 = data-port read value (optional)
    python3 - "$1" "$2" "${3:-0}" <<'PY'
import sys
from z80_python import Z80CPU

with open(sys.argv[1], "rb") as f:
    data = f.read()
lsr_value = int(sys.argv[2])
data_in_value = int(sys.argv[3])

base = 0x0100
memory = bytearray(0x10000)
memory[base:base + len(data)] = data

writes = []
reads = []


def read_port(port):
    port &= 0xFF
    reads.append(port)
    if port == 0xED:
        return lsr_value
    if port == 0xE8:
        return data_in_value
    return 0xFF


def write_port(port, value):
    port &= 0xFF
    writes.append((port, value))


cpu = Z80CPU(memory.__getitem__, memory.__setitem__, read_port=read_port, write_port=write_port)
cpu.pc = base
for _ in range(2_000_000):
    pc_before = cpu.pc
    cpu.step()
    if cpu.pc == pc_before:  # "halt: jmp halt"
        break
else:
    sys.exit("simulator never reached the halt loop (step limit exceeded)")

hl = (cpu.h << 8) | cpu.l
sys.stdout.write(str(hl) + "|" + ",".join(f"{p}:{v}" for p, v in writes) + "|" + ",".join(str(r) for r in reads))
PY
}

cp "$ROOT_DIR/src/rt/h8/h8.h" "$ROOT_DIR/src/rt/h8/h8.c" .
"$RCC" --target=8080 --format=coff h8.c >/dev/null

# h8_putc(c) busy-waits on H8_UART_THRE (LSR bit 5), then issues exactly
# one OUT to the data port ($E8) with that byte - nothing else observable.
cat >putc_main.c <<'EOF'
#include "h8.h"
int main() {
    h8_putc('A');
    return 0;
}
EOF
"$RCC" --target=8080 --format=coff putc_main.c >/dev/null
"$RCC" --link --target=8080 --format=raw --out=putc.flat build/putc_main.o build/h8.o

result="$(run_z80 "$PWD/putc.flat" 32)" || { echo "FAIL h8_putc: $result"; fail=1; }
IFS='|' read -r _ writes _ <<<"$result"
python3 - "$writes" <<'PY' || fail=1
import sys
writes = sys.argv[1]
assert writes == "232:65", f"expected exactly one write (232:65), got {writes!r}"
print("PASS h8_putc_writes_one_byte_to_data_port")
PY

# h8_puts(s) writes s's own bytes to the data port in order, one
# h8_putc() call at a time, with no newline translation.
cat >puts_main.c <<'EOF'
#include "h8.h"
int main() {
    h8_puts("HI\r\n");
    return 0;
}
EOF
"$RCC" --target=8080 --format=coff puts_main.c >/dev/null
"$RCC" --link --target=8080 --format=raw --out=puts.flat build/puts_main.o build/h8.o

result="$(run_z80 "$PWD/puts.flat" 32)" || { echo "FAIL h8_puts: $result"; fail=1; }
IFS='|' read -r _ writes _ <<<"$result"
python3 - "$writes" <<'PY' || fail=1
import sys
writes = sys.argv[1]
expected = ",".join(f"232:{b}" for b in b"HI\r\n")
assert writes == expected, f"expected {expected!r}, got {writes!r}"
print("PASS h8_puts_writes_string_in_order")
PY

# h8_getc() busy-waits on H8_UART_DR (LSR bit 0), then returns exactly the
# byte read from the data port ($E8), with no other port touched besides
# the LSR poll.
cat >getc_main.c <<'EOF'
#include "h8.h"
int main() {
    return h8_getc();
}
EOF
"$RCC" --target=8080 --format=coff getc_main.c >/dev/null
"$RCC" --link --target=8080 --format=raw --out=getc.flat build/getc_main.o build/h8.o

result="$(run_z80 "$PWD/getc.flat" 1 90)" || { echo "FAIL h8_getc: $result"; fail=1; }
IFS='|' read -r hl writes reads <<<"$result"
python3 - "$hl" "$writes" "$reads" <<'PY' || fail=1
import sys
hl = int(sys.argv[1])
writes = sys.argv[2]
reads = sys.argv[3].split(",")
assert hl == 90, f"expected h8_getc() == 90, got {hl}"
assert writes == "", f"expected no writes, got {writes!r}"
assert "237" in reads, "expected an LSR ($ED) poll before the data-port read"
assert "232" in reads, "expected a data-port ($E8) read"
print("PASS h8_getc_returns_byte_from_data_port")
PY

# h8_uart_status() returns the LSR byte unchanged, bits beyond DR/THRE
# included - callers besides h8_putc()/h8_getc() may want to check other
# bits (e.g. framing/overrun errors) themselves.
cat >status_main.c <<'EOF'
#include "h8.h"
int main() {
    return h8_uart_status();
}
EOF
"$RCC" --target=8080 --format=coff status_main.c >/dev/null
"$RCC" --link --target=8080 --format=raw --out=status.flat build/status_main.o build/h8.o

result="$(run_z80 "$PWD/status.flat" 221)" || { echo "FAIL h8_uart_status: $result"; fail=1; }
IFS='|' read -r hl _ reads <<<"$result"
python3 - "$hl" "$reads" <<'PY' || fail=1
import sys
hl = int(sys.argv[1])
reads = sys.argv[2].split(",")
assert hl == 221, f"expected h8_uart_status() == 221 (0xDD), got {hl}"
assert "237" in reads, "expected an LSR ($ED) read"
print("PASS h8_uart_status_returns_lsr_unchanged")
PY

exit $fail
