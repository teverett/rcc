#!/usr/bin/env bash
# Boots a real --target=i386-pcbios --format=img floppy image under qemu-system-i386's own BIOS
# emulation, from a cold reset (qemu_pcbios_boot_run.py) - the one test in this project that goes
# all the way through real BIOS POST, PcBiosBootSector.cpp's own INT 13h load and protected-mode
# switch, and into a real compiled program, rather than stopping at a byte-layout check (that's
# what tests/pcbios_boot_format_test.cpp already covers).
#
# Usage: tests/run_pcbios_boot_tests.sh [path/to/rcc]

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

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"

BASE=0x7e00
fail=0

# `main()`'s return value ends up in EAX right before the entry stub's own `hlt` - see
# I386LinkerFactory.cpp's pcBiosEntryAsm(): `mov al,0xFF`/`out 0x21,al` (2+2 bytes), `mov
# al,0xFF`/`out 0xA1,al` (2+2 bytes), `fninit` (2 bytes), `call fn_main` (5 bytes), `hlt` - 15
# fixed bytes before the hlt opcode, independent of the program linked after it, confirmed below
# against the actual --format=raw link rather than assumed.
run_case() {
    local name="$1" retval="$2"
    cat >main.c <<EOF
int main() {
    return $retval;
}
EOF
    "$RCC" --target=i386-pcbios --format=coff main.c >/dev/null
    "$RCC" --link --target=i386-pcbios --format=raw --base=$BASE --out=prog.flat build/main.o >/dev/null
    "$RCC" --link --target=i386-pcbios --format=img --base=$BASE --out=prog.img build/main.o >/dev/null

    local halt_addr
    halt_addr="$(python3 -c "
data = open('prog.flat', 'rb').read()
assert data[15] == 0xf4, 'expected hlt (0xf4) at entry-stub offset 15, got 0x%02x' % data[15]
print($BASE + 15)
")"

    local out
    if ! out="$(python3 "$SCRIPT_DIR/qemu_pcbios_boot_run.py" prog.img --halt-addr "$halt_addr" --timeout 40)"; then
        echo "FAIL $name: qemu_pcbios_boot_run.py failed"
        echo "$out"
        return 1
    fi

    local cs eax_hex expect_hex
    cs="$(echo "$out" | grep -oE 'CS=[0-9a-fA-F]+' | cut -d= -f2)"
    eax_hex="$(echo "$out" | grep -oE 'EAX=[0-9a-fA-F]+' | cut -d= -f2)"
    expect_hex="$(printf '%08x' "$retval")"

    if [ "$cs" != "0008" ]; then
        echo "FAIL $name: expected CS=0008 (the flat code selector - proves the protected-mode switch happened), got CS=$cs"
        return 1
    fi
    if [ "$eax_hex" != "$expect_hex" ]; then
        echo "FAIL $name: expected EAX=$expect_hex (main()'s return value $retval), got EAX=$eax_hex"
        return 1
    fi
    echo "PASS $name (CS=$cs EAX=$eax_hex, booted via real BIOS from $halt_addr)"
}

run_case pcbios_boot_return_42 42 || fail=1
run_case pcbios_boot_return_7 7 || fail=1

exit $fail
