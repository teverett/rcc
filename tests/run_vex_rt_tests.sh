#!/usr/bin/env bash
# Exercises src/rt/vex/vex.c's public functions, and the _ion()/_iof() intrinsics, under the
# vendored reference interpreter (tests/sim/vex/vex.c). Each program is compiled, linked with
# vex.lib into a vex-raw image and run; the test checks its stdout, stderr and exit status. The
# interrupt tests use the interpreter's -I N (raise IRQ every N instructions) and -n N (raise NMI
# before instruction N) hooks, and -i (a real 100ms IRQ timer) to wake vex_hlt().
#
# Usage: tests/run_vex_rt_tests.sh [path/to/rcc]

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
RCC="$ROOT_DIR/build/bin/rcc"
[ $# -ge 1 ] && RCC="$1"
RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"

fail=0

if ! "${CC:-cc}" -O2 -o vex_interp "$SCRIPT_DIR/sim/vex/vex.c"; then
    echo "failed to build the vendored vex interpreter (tests/sim/vex/vex.c)" >&2
    exit 1
fi

cp "$ROOT_DIR/src/rt/vex/vex.h" "$ROOT_DIR/src/rt/vex/vex.c" .
if ! "$RCC" --target=vex --format=coff --out=vex.lib vex.c >build.log 2>&1; then
    echo "FAIL: vex.c does not compile"
    sed 's/^/    /' build.log
    exit 1
fi

# check NAME EXPECTED_STATUS EXPECTED_STDOUT EXPECTED_STDERR STDIN [INTERPRETER FLAGS...]:
# compiles NAME.c (already written), links it with vex.lib and runs it.
check() {
    local name="$1" want_status="$2" want_out="$3" want_err="$4" input="$5"
    shift 5
    if ! "$RCC" --target=vex --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 ||
       ! "$RCC" --link --platform=vex-raw --out="$name.raw" "$name.o" vex.lib >>"$name.log" 2>&1; then
        echo "FAIL $name: build error"
        sed 's/^/    /' "$name.log"
        fail=1
        return
    fi
    local out err status
    out="$(printf '%s' "$input" | ./vex_interp -s 20000000 "$@" "$name.raw" 2>"$name.err")"
    status=$?
    err="$(cat "$name.err")"
    if [ "$status" -ne "$want_status" ] || [ "$out" != "$want_out" ] || [ "$err" != "$want_err" ]; then
        echo "FAIL $name: status=$status stdout='$out' stderr='$err'" \
             "(want status=$want_status stdout='$want_out' stderr='$want_err')"
        fail=1
        return
    fi
    echo "PASS $name"
}

cat >console_out.c <<'EOF'
#include "vex.h"
int main() {
    vex_puts("out");
    vex_putc('!');
    vex_eputs("err");
    vex_eputc('?');
    return 0;
}
EOF
check console_out 0 'out!' 'err?' ''

cat >console_echo.c <<'EOF'
#include "vex.h"
int main() {
    unsigned char c;
    while (!vex_eof()) {
        c = vex_getc();
        if (c >= 'a' && c <= 'z') c = c - 32;
        vex_putc(c);
    }
    if (vex_getc() != 0) vex_exit(9);
    return 0;
}
EOF
check console_echo 0 'HELLO' '' 'hello'

cat >exit_status.c <<'EOF'
#include "vex.h"
int main() {
    vex_puts("a");
    vex_exit(42);
    vex_puts("b");
    return 0;
}
EOF
check exit_status 42 'a' '' ''

cat >exit_low_byte.c <<'EOF'
#include "vex.h"
int main() {
    vex_exit(0x107);
    return 0;
}
EOF
check exit_low_byte 7 '' '' ''

cat >port_io.c <<'EOF'
#include "vex.h"
int main() {
    unsigned char c;
    vex_out(0x18, 'P');
    vex_out(0x19, 'E');
    c = vex_in(0x10);
    vex_out(0x18, c);
    if (vex_in(0x11) != 1) vex_exit(3);
    if (vex_in(0x42) != 0) vex_exit(4);
    vex_out(0x42, 'x');
    return 0;
}
EOF
check port_io 0 'PQ' 'E' 'Q'

cat >port_halt.c <<'EOF'
#include "vex.h"
int main() {
    vex_out(0x00, 17);
    vex_putc('x');
    return 0;
}
EOF
check port_halt 17 '' '' ''

# The IRQ handler counts ticks; with `ie` set, -I 500 delivers several of them.
cat >irq_handler.c <<'EOF'
#include "vex.h"
int ticks;
void on_irq() {
    ticks = ticks + 1;
}
int main() {
    int i;
    vex_set_irq_handler(&on_irq);
    vex_sei();
    i = 0;
    while (ticks < 3) {
        i = i + 1;
    }
    vex_cli();
    vex_putc('0' + ticks);
    return 0;
}
EOF
check irq_handler 0 '3' '' '' -I 500

# With `ie` clear the same pending IRQs are never delivered.
cat >irq_masked.c <<'EOF'
#include "vex.h"
int ticks;
void on_irq() {
    ticks = ticks + 1;
}
int main() {
    int i;
    vex_set_irq_handler(&on_irq);
    vex_cli();
    i = 0;
    while (i < 2000) {
        i = i + 1;
    }
    vex_putc('0' + ticks);
    return 0;
}
EOF
check irq_masked 0 '0' '' '' -I 200

# The handler preserves every register the interrupted code had live: the loop's arithmetic
# keeps running correctly across many deliveries.
cat >irq_preserves_state.c <<'EOF'
#include "vex.h"
int ticks;
int scratch;
void on_irq() {
    int a;
    int b;
    a = 123;
    b = 456;
    scratch = a * b + ticks;
    ticks = ticks + 1;
}
int sum_to(int n) {
    int s;
    int i;
    s = 0;
    for (i = 1; i <= n; i = i + 1) s = s + i;
    return s;
}
int main() {
    vex_set_irq_handler(&on_irq);
    vex_sei();
    if (sum_to(3000) != 4501500) vex_exit(5);
    vex_cli();
    if (ticks < 10) vex_exit(6);
    return 0;
}
EOF
check irq_preserves_state 0 '' '' '' -I 97

# NMI is delivered even with `ie` clear. Installing a handler takes about 4,700 instructions, so
# -n 20000 raises the NMI after the vectors are set.
cat >nmi_handler.c <<'EOF'
#include "vex.h"
int hits;
void on_nmi() {
    hits = hits + 1;
}
int main() {
    int i;
    vex_set_nmi_handler(&on_nmi);
    vex_cli();
    i = 0;
    while (hits == 0 && i < 100000) {
        i = i + 1;
    }
    vex_putc('0' + hits);
    return 0;
}
EOF
check nmi_handler 0 '1' '' '' -n 20000

# Both vectors installed at once dispatch to their own handlers.
cat >nmi_and_irq.c <<'EOF'
#include "vex.h"
int irqs;
int nmis;
void on_irq() {
    irqs = irqs + 1;
}
void on_nmi() {
    nmis = nmis + 1;
}
int main() {
    vex_set_irq_handler(&on_irq);
    vex_set_nmi_handler(&on_nmi);
    vex_sei();
    while (irqs < 2 || nmis < 1) {
    }
    vex_cli();
    vex_putc('0' + nmis);
    return 0;
}
EOF
check nmi_and_irq 0 '1' '' '' -I 400 -n 20000

# vex_hlt() returns once the -i timer's IRQ is pending, even with interrupts masked.
cat >hlt_masked.c <<'EOF'
#include "vex.h"
int main() {
    vex_cli();
    vex_hlt();
    vex_putc('w');
    vex_hlt();
    vex_putc('w');
    return 0;
}
EOF
check hlt_masked 0 'ww' '' '' -i

# vex_hlt() with interrupts enabled runs the handler before returning.
cat >hlt_handler.c <<'EOF'
#include "vex.h"
int ticks;
void on_irq() {
    ticks = ticks + 1;
}
int main() {
    vex_set_irq_handler(&on_irq);
    vex_sei();
    vex_hlt();
    vex_hlt();
    vex_cli();
    vex_putc('0' + ticks);
    return 0;
}
EOF
check hlt_handler 0 '2' '' '' -i

# _ion()/_iof() compile to SEI/CLI.
cat >intrinsic_ion.c <<'EOF'
#include "vex.h"
int ticks;
void on_irq() {
    ticks = ticks + 1;
}
int main() {
    vex_set_irq_handler(&on_irq);
    _ion();
    while (ticks < 2) {
    }
    _iof();
    vex_putc('0' + ticks);
    return 0;
}
EOF
check intrinsic_ion 0 '2' '' '' -I 300

cat >intrinsic_iof.c <<'EOF'
#include "vex.h"
int ticks;
void on_irq() {
    ticks = ticks + 1;
}
int main() {
    int i;
    vex_set_irq_handler(&on_irq);
    _ion();
    _iof();
    for (i = 0; i < 2000; i = i + 1) {
    }
    vex_putc('0' + ticks);
    return 0;
}
EOF
check intrinsic_iof 0 '0' '' '' -I 200

if [ "$fail" -ne 0 ]; then
    exit 1
fi
echo "all vex runtime tests passed"
