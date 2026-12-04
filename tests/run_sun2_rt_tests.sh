#!/usr/bin/env bash
# Tests src/rt/sun2/sun2.c: no verified Sun-2 emulator exists for this project yet (see
# docs/known-bugs.md), so this verifies as much as possible without execution - that the
# library builds warning-free, that each function's generated assembly loads the exact
# `sunromvec` field offset its header comment documents (src/rt/sun2/sun2.h) through the right
# shape (MOVEA.L <offset>.l,A0 then JSR (A0), with a stack push/cleanup around the call for the
# two functions that pass an argument) - and that the *linked* image (examples/68010-sun2's
# own main.c against sun2.lib) contains that exact byte pattern for real, not just in the
# pre-link assembly text.
#
# Usage: tests/run_sun2_rt_tests.sh [path/to/rcc]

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

LIB_DIR="$ROOT_DIR/src/rt/sun2"
tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
mkdir build
cp "$LIB_DIR"/sun2.h "$LIB_DIR"/sun2.c .

fail=0
pass=0

if "$RCC" --target=68010-sun2 --format=coff --dump-asm --out=build/sun2.o sun2.c >sun2.log 2>&1 \
    && [ ! -s sun2.log ]; then
    echo "PASS sun2_builds_without_warnings"
    pass=$((pass + 1))
else
    echo "FAIL sun2_builds_without_warnings"
    sed 's/^/    /' sun2.log
    fail=1
fi

# Extracts the text of one function from the --dump-asm output (build/sun2.s68): from its
# "fn_<name>:" label up to (not including) the next top-level label.
func_text() {
    awk "/^fn_$1:/{p=1} p{print} /^fn_$1:/{next} p && /^[a-zA-Z_][a-zA-Z0-9_]*:/ && !/^fn_$1:/{exit}" build/sun2.s68
}

check_func() {
    local name="$1" offset="$2" pushes="$3"
    local text
    text="$(func_text "$name")"
    if ! echo "$text" | grep -qi "movea\.l ${offset}\.l,a0"; then
        echo "FAIL ${name}_loads_its_romvec_offset: expected 'movea.l ${offset}.l,a0' in:"
        echo "$text" | sed 's/^/    /'
        fail=1
        return
    fi
    if ! echo "$text" | grep -q "jsr (a0)"; then
        echo "FAIL ${name}_calls_through_a0: expected 'jsr (a0)' in:"
        echo "$text" | sed 's/^/    /'
        fail=1
        return
    fi
    if [ "$pushes" = "yes" ] && { ! echo "$text" | grep -q -- "-(sp)" || ! echo "$text" | grep -q "addq.l #4,sp"; }; then
        echo "FAIL ${name}_pushes_and_cleans_up_its_argument: expected a '-(sp)' push and an 'addq.l #4,sp' cleanup in:"
        echo "$text" | sed 's/^/    /'
        fail=1
        return
    fi
    echo "PASS ${name}_loads_its_romvec_offset"
    pass=$((pass + 1))
}

# Field offsets from src/rt/sun2/sun2.h's own header comment (index*4 through the Firmware
# Design Document's chapter 10 field list): v_getchar=0x14, v_putchar=0x18, v_mayget=0x1c,
# v_mayput=0x20, v_fwritechar=0x50, v_fwritestr=0x5c.
check_func sun2_getc 0x14 no
check_func sun2_maygetc 0x1c no
check_func sun2_putc 0x18 yes
check_func sun2_mayputc 0x20 yes
check_func sun2_fwritechar 0x50 yes
check_func sun2_fwritestr 0x5c yes

# v_fbaddr (0x54=84) and v_font would be "Address of X" fields (one dereference: the field's
# own value already is the address) if this library exposed the latter; v_fbthere (0x7c=124),
# v_screen_x (0x40=64) and v_screen_y (0x44=68) are pointer-to-value fields (two dereferences -
# see sun2.h's own comment on the distinction, confirmed against v_memorysize's explicit "stored
# in *romp->v_memorysize" wording). Checked here as "moveq #<offset>,d0" (the small-constant
# load this backend's own emitLoadImm() uses for these in-range values) followed by one or two
# "move.l (a0),d0" dereferences.
check_deref() {
    local name="$1" offset="$2" count="$3"
    local text derefs
    text="$(func_text "$name")"
    if ! echo "$text" | grep -q "moveq #${offset},d0"; then
        echo "FAIL ${name}_loads_its_romvec_offset: expected 'moveq #${offset},d0' in:"
        echo "$text" | sed 's/^/    /'
        fail=1
        return
    fi
    derefs="$(echo "$text" | grep -cE "move\.[lb] \(a0\),d0")"
    if [ "$derefs" -ne "$count" ]; then
        echo "FAIL ${name}_dereferences_${count}_times: found $derefs '(a0)' dereferences, not $count, in:"
        echo "$text" | sed 's/^/    /'
        fail=1
        return
    fi
    echo "PASS ${name}_loads_its_romvec_offset"
    pass=$((pass + 1))
}

check_deref sun2_fb_addr 84 1
check_deref sun2_fb_present 124 2
check_deref sun2_cursor_x 64 2
check_deref sun2_cursor_y 68 2
# v_translation (0x38=56) and v_keybid (0x3c=60) are also pointer-to-value fields; v_keybid's
# target is a byte (unsigned char), so its second dereference is move.b, not move.l - the only
# reason check_deref() above matches both move.l and move.b.
check_deref sun2_keyboard_translation 56 2
check_deref sun2_keyboard_id 60 2

# v_getkey (0x30=48) and v_initgetkey (0x34=52) are plain function calls like sun2_getc/
# sun2_putc, but take no argument (so no push/cleanup to check, unlike check_func()'s other
# callers).
check_no_arg_call() {
    local name="$1" offset="$2"
    local text
    text="$(func_text "$name")"
    if echo "$text" | grep -qi "movea\.l ${offset}\.l,a0" && echo "$text" | grep -q "jsr (a0)"; then
        echo "PASS ${name}_loads_its_romvec_offset"
        pass=$((pass + 1))
    else
        echo "FAIL ${name}_loads_its_romvec_offset: expected 'movea.l ${offset}.l,a0' then 'jsr (a0)' in:"
        echo "$text" | sed 's/^/    /'
        fail=1
    fi
}
check_no_arg_call sun2_getkey 0x30
check_no_arg_call sun2_initkey 0x34

# sun2_set_pixel()/sun2_clear_pixel()/sun2_fb_clear() all compute their target address from
# sun2_fb_addr()'s own return value rather than hardcoding sun2_fb_addr()'s offset again.
for fn in sun2_set_pixel sun2_clear_pixel sun2_fb_clear; do
    if func_text "$fn" | grep -q "jsr fn_sun2_fb_addr"; then
        echo "PASS ${fn}_calls_sun2_fb_addr"
        pass=$((pass + 1))
    else
        echo "FAIL ${fn}_calls_sun2_fb_addr: expected a call to fn_sun2_fb_addr in:"
        func_text "$fn" | sed 's/^/    /'
        fail=1
    fi
done

# End-to-end: link examples/68010-sun2's own main.c (which calls sun2_putc()) against sun2.lib
# and confirm the final image - not just the pre-link assembly - has the real byte pattern for
# "MOVEA.L $00000018,A0" (opcode 0x2079, An=0, then the absolute address as a 32-bit word):
# 2079 0000 0018.
if "$RCC" --target=68010-sun2 --format=coff --out=build/sun2lib.o sun2.c >/dev/null 2>&1 \
    && "$RCC" --platform=68010-sun2-raw --out=build/main.o "$ROOT_DIR/examples/68010-sun2/main.c" >link.log 2>&1 \
    && "$RCC" --link --platform=68010-sun2-raw --out=build/main.raw build/main.o build/sun2lib.o >>link.log 2>&1; then
    if xxd build/main.raw | grep -q "2079 0000 0018"; then
        echo "PASS linked_image_calls_through_v_putchars_real_offset"
        pass=$((pass + 1))
    else
        echo "FAIL linked_image_calls_through_v_putchars_real_offset: byte pattern '2079 0000 0018' not found"
        fail=1
    fi
else
    echo "FAIL linked_image_builds: compile/link error"
    sed 's/^/    /' link.log
    fail=1
fi

echo "$pass passed"
exit $fail
