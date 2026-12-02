#!/usr/bin/env bash
# Tests src/rt/pcboot/ (pcboot.c) by booting a real --target=i386-pcbios --format=img floppy
# image under qemu-system-i386's own BIOS (same technique as run_pcbios_boot_tests.sh), then
# reading the VGA text buffer at 0xB8000 back over qemu's gdb stub to confirm pcboot_puts()/
# pcboot_clear_screen()/pcboot_set_attr()/pcboot_set_cursor() actually wrote what they should -
# there is no py65-style simulator for this target (it needs a real protected-mode switch), so
# this is the one real check available, same spirit as run_pcbios_boot_tests.sh's own comment.
#
# Usage: tests/run_pcboot_rt_tests.sh [path/to/rcc]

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
if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "qemu-system-i386 not found on PATH - install it (e.g. 'brew install qemu') - skipping real BIOS boot test" >&2
    exit 0
fi
if ! command -v python3 >/dev/null 2>&1; then
    echo "python3 not found on PATH - needed to talk to qemu's gdb stub - skipping real BIOS boot test" >&2
    exit 0
fi

PCBOOT_LIB="$ROOT_DIR/src/rt/pcboot/pcboot.lib"
make -C "$ROOT_DIR/src/rt/pcboot" RCC="$RCC" >/dev/null

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"

BASE=0x7e00
fail=0

run_case() {
    local name="$1" src="$2" checker="$3"
    mkdir -p build
    cat >main.c <<EOF
$src
EOF
    "$RCC" --target=i386-pcbios --format=coff --out=build/main.o main.c >/dev/null
    "$RCC" --link --target=i386-pcbios --format=raw --base=$BASE --out=prog.flat build/main.o "$PCBOOT_LIB" >/dev/null
    "$RCC" --link --target=i386-pcbios --format=img --base=$BASE --out=prog.img build/main.o "$PCBOOT_LIB" >/dev/null

    local halt_addr
    halt_addr="$(python3 -c "
data = open('prog.flat', 'rb').read()
assert data[15] == 0xf4, 'expected hlt (0xf4) at entry-stub offset 15, got 0x%02x' % data[15]
print($BASE + 15)
")"

    if ! python3 "$SCRIPT_DIR/run_pcboot_rt_check.py" prog.img "$halt_addr" "$checker"; then
        echo "FAIL $name"
        return 1
    fi
    echo "PASS $name"
}

run_case pcboot_puts_after_clear '
#include "'"$ROOT_DIR"'/src/rt/pcboot/pcboot.h"
int main() {
    pcboot_clear_screen();
    pcboot_puts("hi");
    return 0;
}
' 'vga[0:4] == b"h\x07i\x07" and vga[4:8] == b" \x07 \x07"' || fail=1

run_case pcboot_set_attr_and_cursor '
#include "'"$ROOT_DIR"'/src/rt/pcboot/pcboot.h"
int main() {
    pcboot_clear_screen();
    pcboot_set_attr(0x1F);
    pcboot_set_cursor(2, 3);
    pcboot_putchar(88);
    return 0;
}
' 'vga[(2*80+3)*2:(2*80+3)*2+2] == b"X\x1f"' || fail=1

exit $fail
