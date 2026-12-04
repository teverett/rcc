#!/usr/bin/env bash
# Tests src/rt/ipx/ipx.c on qemu-system-sparc through tests/sparc_qemu.py.
#
# Each test is a C program that #includes ipx.h and links against ipx.lib, built with
# --link --target=sparc --format=raw; the linker's synthesized _start calls main() and
# halts, so main()'s return value ends up in %o0 - this script runs the image and checks it.
#
# Usage: tests/run_ipx_rt_tests.sh [path/to/rcc]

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
if ! command -v qemu-system-sparc >/dev/null 2>&1; then
    echo "qemu-system-sparc not found on PATH - install it (e.g. 'brew install qemu')" >&2
    exit 1
fi

export PYTHONDONTWRITEBYTECODE=1
IPX_DIR="$ROOT_DIR/src/rt/ipx"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$IPX_DIR"/ipx.h "$IPX_DIR"/ipx.c .

fail=0
pass=0

ok() {
    echo "PASS $1"
    pass=$((pass + 1))
}

bad() {
    echo "FAIL $1"
    [ -n "${2:-}" ] && sed 's/^/    /' "$2"
    fail=1
}

# The library build itself must be warning-free.
if "$RCC" --target=sparc --format=coff --out=ipx.o ipx.c >ipx.log 2>&1 && [ ! -s ipx.log ]; then
    ok ipx_builds_without_warnings
else
    bad ipx_builds_without_warnings ipx.log
fi

cat >check.py <<'PY'
import sys
sys.path.insert(0, sys.argv[1])
import sparc_qemu
got = sparc_qemu.run(sys.argv[2])
if got is None:
    sys.exit("qemu never settled")
want = int(sys.argv[3], 0)
if got >= 0x80000000:
    got -= 0x100000000
if got != want:
    sys.exit("%%o0 = %d (0x%08X), want %d" % (got, got & 0xFFFFFFFF, want))
PY

# t NAME EXPECTED: builds NAME.c, links it with ipx.o, runs it, and checks %o0 == EXPECTED.
t() {
    local name="$1"
    local expected="$2"
    if "$RCC" --target=sparc --format=coff --out="$name.o" "$name.c" >"$name.log" 2>&1 \
        && "$RCC" --link --target=sparc --format=raw --out="$name.raw" "$name.o" ipx.o >>"$name.log" 2>&1 \
        && python3 check.py "$SCRIPT_DIR" "$name.raw" "$expected" >>"$name.log" 2>&1; then
        ok "$name"
    else
        bad "$name" "$name.log"
    fi
}

# --- ipx_halt ---

cat >halt_stops_before_fallthrough.c <<'EOF'
#include "ipx.h"
int reached;
int main() {
    reached = 1;
    ipx_halt();
    reached = 99;  // must never run
    return reached;
}
EOF
t halt_stops_before_fallthrough 1

cat >halt_from_nested_call.c <<'EOF'
#include "ipx.h"
void give_up() {
    ipx_halt();
}
int main() {
    give_up();
    return 42;  // unreachable - give_up() never returns
}
EOF
t halt_from_nested_call 0

# --- ipx_memset/ipx_memcpy/ipx_memmove/ipx_memcmp ---

cat >memset_fills_range.c <<'EOF'
#include "ipx.h"
char buf[8];
int main() {
    int i;
    buf[0] = 1;
    buf[7] = 1;
    ipx_memset(&buf[1], 65, 5);
    if (buf[0] != 1 || buf[7] != 1) return 2;
    i = 1;
    while (i <= 5) {
        if (buf[i] != 65) return 3;
        i = i + 1;
    }
    return 1;
}
EOF
t memset_fills_range 1

cat >memset_zero_length_is_noop.c <<'EOF'
#include "ipx.h"
char buf[4];
int main() {
    buf[0] = 9;
    ipx_memset(&buf[0], 0, 0);
    return buf[0] == 9;
}
EOF
t memset_zero_length_is_noop 1

cat >memcpy_copies_bytes.c <<'EOF'
#include "ipx.h"
char src[4];
char dst[4];
int main() {
    src[0] = 10;
    src[1] = 20;
    src[2] = 30;
    src[3] = 40;
    ipx_memcpy(&dst[0], &src[0], 4);
    return dst[0] + dst[1] + dst[2] + dst[3];
}
EOF
t memcpy_copies_bytes 100

cat >memmove_handles_forward_overlap.c <<'EOF'
#include "ipx.h"
char buf[6];
int main() {
    buf[0] = 1;
    buf[1] = 2;
    buf[2] = 3;
    buf[3] = 4;
    buf[4] = 5;
    // Shift [0..3] right by one, into [1..4] - src starts below dst, so a forward byte
    // copy would clobber src[1..3] before it's read; ipx_memmove() must copy backward.
    ipx_memmove(&buf[1], &buf[0], 4);
    if (buf[1] != 1 || buf[2] != 2 || buf[3] != 3 || buf[4] != 4) return 2;
    return 1;
}
EOF
t memmove_handles_forward_overlap 1

cat >memmove_handles_backward_overlap.c <<'EOF'
#include "ipx.h"
char buf[6];
int main() {
    buf[1] = 1;
    buf[2] = 2;
    buf[3] = 3;
    buf[4] = 4;
    // Shift [1..4] left by one, into [0..3] - src starts above dst, so a backward byte
    // copy would clobber src[2..4] before it's read; ipx_memmove() must copy forward.
    ipx_memmove(&buf[0], &buf[1], 4);
    if (buf[0] != 1 || buf[1] != 2 || buf[2] != 3 || buf[3] != 4) return 2;
    return 1;
}
EOF
t memmove_handles_backward_overlap 1

cat >memcmp_orders_by_first_difference.c <<'EOF'
#include "ipx.h"
char a[3];
char b[3];
int main() {
    a[0] = 5;
    a[1] = 5;
    a[2] = 5;
    b[0] = 5;
    b[1] = 9;
    b[2] = 0;
    if (ipx_memcmp(&a[0], &b[0], 1) != 0) return 2;
    if (ipx_memcmp(&a[0], &b[0], 2) >= 0) return 3;
    return 1;
}
EOF
t memcmp_orders_by_first_difference 1

# --- ipx_strlen/ipx_strcpy/ipx_strncpy ---

cat >strlen_counts_to_nul.c <<'EOF'
#include "ipx.h"
char s[6];
int main() {
    s[0] = 'H';
    s[1] = 'I';
    s[2] = 0;
    s[3] = 'X';
    return ipx_strlen(&s[0]);
}
EOF
t strlen_counts_to_nul 2

cat >strlen_empty_string.c <<'EOF'
#include "ipx.h"
char s[1];
int main() {
    s[0] = 0;
    return ipx_strlen(&s[0]) == 0;
}
EOF
t strlen_empty_string 1

cat >strcpy_copies_including_nul.c <<'EOF'
#include "ipx.h"
char src[4];
char dst[4];
int main() {
    src[0] = 'O';
    src[1] = 'K';
    src[2] = 0;
    dst[3] = 77;
    ipx_strcpy(&dst[0], &src[0]);
    if (dst[0] != 'O' || dst[1] != 'K' || dst[2] != 0) return 2;
    if (dst[3] != 77) return 3;  // strcpy must not touch past the copied NUL
    return 1;
}
EOF
t strcpy_copies_including_nul 1

cat >strncpy_pads_short_source.c <<'EOF'
#include "ipx.h"
char src[3];
char dst[5];
int main() {
    int i;
    src[0] = 'A';
    src[1] = 'B';
    src[2] = 0;
    i = 0;
    while (i < 5) {
        dst[i] = 9;
        i = i + 1;
    }
    ipx_strncpy(&dst[0], &src[0], 4);
    if (dst[0] != 'A' || dst[1] != 'B' || dst[2] != 0 || dst[3] != 0) return 2;
    if (dst[4] != 9) return 3;  // byte 4 is past n=4, must be untouched
    return 1;
}
EOF
t strncpy_pads_short_source 1

# --- ipx_strcmp/ipx_strncmp ---

cat >strcmp_equal_strings.c <<'EOF'
#include "ipx.h"
char a[4];
char b[4];
int main() {
    a[0] = 'c';
    a[1] = 'a';
    a[2] = 't';
    a[3] = 0;
    b[0] = 'c';
    b[1] = 'a';
    b[2] = 't';
    b[3] = 0;
    return ipx_strcmp(&a[0], &b[0]) == 0;
}
EOF
t strcmp_equal_strings 1

cat >strcmp_differing_strings.c <<'EOF'
#include "ipx.h"
char a[2];
char b[2];
int main() {
    a[0] = 'a';
    a[1] = 0;
    b[0] = 'b';
    b[1] = 0;
    if (ipx_strcmp(&a[0], &b[0]) >= 0) return 2;
    if (ipx_strcmp(&b[0], &a[0]) <= 0) return 3;
    return 1;
}
EOF
t strcmp_differing_strings 1

cat >strncmp_stops_at_n.c <<'EOF'
#include "ipx.h"
char a[4];
char b[4];
int main() {
    a[0] = 'a';
    a[1] = 'b';
    a[2] = 'X';
    a[3] = 0;
    b[0] = 'a';
    b[1] = 'b';
    b[2] = 'Y';
    b[3] = 0;
    if (ipx_strncmp(&a[0], &b[0], 2) != 0) return 2;
    if (ipx_strncmp(&a[0], &b[0], 3) == 0) return 3;
    return 1;
}
EOF
t strncmp_stops_at_n 1

# --- ipx_abs ---

cat >abs_negative_and_positive.c <<'EOF'
#include "ipx.h"
int main() {
    if (ipx_abs(-5) != 5) return 2;
    if (ipx_abs(5) != 5) return 3;
    if (ipx_abs(0) != 0) return 4;
    return 1;
}
EOF
t abs_negative_and_positive 1

# --- ipx_itoa/ipx_utoa ---

cat >itoa_positive_value.c <<'EOF'
#include "ipx.h"
char buf[12];
int main() {
    int n;
    n = ipx_itoa(12345, &buf[0]);
    if (n != 5) return 2;
    if (buf[0] != '1' || buf[1] != '2' || buf[2] != '3' || buf[3] != '4' || buf[4] != '5') return 3;
    if (buf[5] != 0) return 4;
    return 1;
}
EOF
t itoa_positive_value 1

cat >itoa_negative_value.c <<'EOF'
#include "ipx.h"
char buf[12];
int main() {
    int n;
    n = ipx_itoa(-42, &buf[0]);
    if (n != 3) return 2;
    if (buf[0] != '-' || buf[1] != '4' || buf[2] != '2' || buf[3] != 0) return 3;
    return 1;
}
EOF
t itoa_negative_value 1

cat >itoa_zero.c <<'EOF'
#include "ipx.h"
char buf[12];
int main() {
    int n;
    n = ipx_itoa(0, &buf[0]);
    if (n != 1) return 2;
    if (buf[0] != '0' || buf[1] != 0) return 3;
    return 1;
}
EOF
t itoa_zero 1

cat >utoa_matches_itoa_for_nonnegative.c <<'EOF'
#include "ipx.h"
char buf[11];
int main() {
    int n;
    n = ipx_utoa(7, &buf[0]);
    if (n != 1 || buf[0] != '7' || buf[1] != 0) return 2;
    n = ipx_utoa(1000, &buf[0]);
    if (n != 4 || buf[0] != '1' || buf[3] != '0' || buf[4] != 0) return 3;
    return 1;
}
EOF
t utoa_matches_itoa_for_nonnegative 1

echo "$pass passed"
exit $fail
