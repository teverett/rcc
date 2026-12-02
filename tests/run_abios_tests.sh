#!/usr/bin/env bash
# Tests src/rt/abios/, the Advanced BIOS (ABIOS) client library for --target=8086-dos.
# No emulator available to this project implements ABIOS, so there are two kinds of test:
# - build, link and byte checks of the library and the 8086 instructions it relies on
#   (`push`/`pop` of a segment register, `callf [mem]`, a `cs:` override);
# - tests/abios/init_test.c and request_test.c, which run under DOSBox-X against
#   tests/abios/mock_abios.h, a mock ABIOS built from the same IBM manual. Each program
#   writes one byte per check (1 = pass) to RESULT.BIN.
#
# Usage: tests/run_abios_tests.sh [path/to/rcc]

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
if ! command -v dosbox-x >/dev/null 2>&1; then
    echo "dosbox-x not found - install it (e.g. 'brew install dosbox-x' or 'apt-get install dosbox-x')" >&2
    exit 1
fi

ABIOS_DIR="$ROOT_DIR/src/rt/abios"
MSDOS_DIR="$ROOT_DIR/src/rt/msdos"

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$ABIOS_DIR/abios.h" "$ABIOS_DIR/abios.c" "$MSDOS_DIR/msdos.h" "$MSDOS_DIR/msdos.c" .
cp "$SCRIPT_DIR/abios/mock_abios.h" "$SCRIPT_DIR/abios/init_test.c" "$SCRIPT_DIR/abios/request_test.c" .

fail=0
check() {
    local label="$1" ok="$2" detail="$3"
    if [ "$ok" = "1" ]; then
        echo "PASS $label"
    else
        echo "FAIL $label: $detail"
        fail=1
    fi
}

hex_of() {
    od -An -tx1 -v "$1" | tr -d '\n' | tr -s ' '
}

# abios_lib_builds_with_no_warnings
out="$("$RCC" --target=8086-dos --format=coff --out=abios.o abios.c 2>&1)"
[ -z "$out" ] && [ -f abios.o ] && ok=1 || ok=0
check abios_lib_builds_with_no_warnings "$ok" "expected clean build, got: $out"
"$RCC" --target=8086-dos --format=coff --out=msdos.o msdos.c >/dev/null

# abios_client_program_links: every public function resolves.
cat >client.c <<'EOF'
#include "abios.h"

unsigned char buf[16];

int main() {
    int status;
    int a;
    int b;
    int c;
    long la;
    long lb;
    status = abios_init();
    if (status != ABIOS_INIT_OK) return status;
    a = abios_lid(ABIOS_DEV_VIDEO, 0) + abios_lid_device(2) + abios_lid_rb_length(2);
    abios_rb_begin(abios_lid(ABIOS_DEV_ASYNC, 0), 0, 0x13);
    abios_rb_set_byte(0x10, 1);
    abios_rb_set_word(0x12, 2);
    abios_rb_set_long(0x14, 3L);
    abios_rb_set_ptr(0x12, &buf[0]);
    abios_rb_set_data_ptrs(3, &buf[0]);
    abios_rb_start();
    a = abios_rb_byte(0x10) + abios_rb_word(0x12);
    la = abios_rb_long(0x14);
    abios_ping(2);
    a = abios_ping_interrupt_level() + abios_ping_arbitration_level() + abios_ping_device_id()
        + abios_ping_unit_count() + abios_ping_flags() + abios_ping_rb_length()
        + abios_ping_secondary_device_id() + abios_ping_revision();
    if (abios_keyboard_available()) abios_ping_keyboard();
    if (abios_video_available()) abios_ping_video();
    abios_video_read_params();
    abios_video_set_mode(3, 2, 1, 0, 1);
    abios_video_rom_fonts(&buf[0]);
    abios_video_save_env(&buf[0], 7);
    abios_video_restore_env(&buf[0], 7, 0);
    abios_video_select_char_blocks(0);
    abios_video_alpha_load(&buf[0], 1, 0, 16, 0, 65);
    abios_video_enhanced_alpha_load(&buf[0], 1, 0, 16, 0, 65);
    abios_video_read_palette(1, &a);
    abios_video_write_palette(1, 2);
    abios_video_read_color(1, &a, &b, &c);
    abios_video_write_color(1, 2, 3, 4, 0);
    abios_video_read_color_block(&buf[0], 0, 4);
    abios_video_write_color_block(&buf[0], 0, 4, 0);
    abios_rtc_read_params();
    abios_rtc_set_24_hour(1);
    abios_rtc_cancel_alarm();
    abios_rtc_cancel_periodic();
    abios_rtc_cancel_update_ended();
    abios_rtc_read_time_date(&buf[0]);
    abios_rtc_write_time_date(&buf[0]);
    abios_a20_enable();
    abios_a20_disable();
    abios_speaker(1331, 32);
    abios_nmi_enable();
    abios_nmi_disable();
    abios_nvram_read_params(&a, &b);
    abios_nvram_read(&buf[0], 1, 0, 4);
    abios_nvram_write(&buf[0], 1, 0, 4);
    abios_nvram_recompute_checksum(1);
    abios_dma_read_params();
    abios_dma_allocate(1);
    abios_dma_deallocate(1);
    abios_dma_disable(1);
    abios_dma_status(1, &la);
    abios_dma_abort(1, &la, &lb);
    abios_dma_mem_to_io(0L, 0L, 1L, 0, 0, 0, 1);
    abios_dma_io_to_mem(0L, 0L, 1L, 0, 0, 0, 1);
    abios_dma_verify(0L, 0L, 1L, 0, 0, 0, 1);
    abios_pos_read_stored(1, &buf[0], &a);
    abios_pos_write_stored(1, &buf[0], a);
    abios_pos_read_dynamic(1, &buf[0], &a);
    abios_pos_write_dynamic(1, &buf[0]);
    abios_kbdsec_max_password(&a);
    abios_kbdsec_enable();
    abios_kbdsec_write_password(&buf[0], 3);
    abios_kbdsec_write_invocation(1);
    abios_kbdsec_write_match(1);
    abios_kbdsec_write_filter1(1);
    abios_kbdsec_write_filter2(1);
    return a;
}
EOF
out="$("$RCC" --target=8086-dos --format=coff --out=client.o client.c 2>&1)"
"$RCC" --link --target=8086-dos --format=raw --out=client.com client.o abios.o >/dev/null
[ -z "$out" ] && [ -s client.com ] && ok=1 || ok=0
check abios_client_program_links "$ok" "expected a clean compile and a nonempty client.com, got: $out"

# abios_link_is_deterministic
"$RCC" --link --target=8086-dos --format=raw --out=client2.com client.o abios.o >/dev/null
if cmp -s client.com client2.com; then ok=1; else ok=0; fi
check abios_link_is_deterministic "$ok" "expected two linked runs to produce identical bytes"

client_hex="$(hex_of client.com)"

# abios_transfer_convention_bytes: abios_rb_start() pushes the anchor segment, the Request
# Block's segment (cs) and offset, reserves 8 bytes, far-calls through the System
# Parameters Table's Common Start Routine pointer and pops 14 bytes (manual Figure 4-6):
# mov ax,[anchor]; push ax; push cs; mov ax,rb; push ax; sub sp,8; call far [sp_table];
# add sp,14.
if echo "$client_hex" | grep -q -E "a1 .. .. 50 0e b8 .. .. 50 83 ec 08 ff 1e .. .. 83 c4 0e"; then ok=1; else ok=0; fi
check abios_transfer_convention_bytes "$ok" "expected a1 ?? ?? 50 0e b8 ?? ?? 50 83 ec 08 ff 1e ?? ?? 83 c4 0e"

# abios_init_call_reads_pointer_through_cs: the Initialize Device Block routine is called
# with DS = the anchor, so the far pointer must be read with a cs: override (2e ff 1e)
# and DS restored (1f) before the result is stored (a3).
if echo "$client_hex" | grep -q -E "8b 0e .. .. 8b 16 .. .. a1 .. .. 1e 8e d8 2e ff 1e .. .. 1f a3 .. .."; then ok=1; else ok=0; fi
check abios_init_call_reads_pointer_through_cs "$ok" "expected ... 1e 8e d8 2e ff 1e ?? ?? 1f a3 ?? ??"

# abios_int15_sets_es_and_ramext_ds: INT 15h/04h and /05h get ES = cs, DI = the table,
# DS = the RAM extension terminator's segment, and a nonzero AH counts as failure.
if echo "$client_hex" | grep -q -E "1e 06 0e 07 8b 3e .. .. a1 .. .. 8b 1e .. .. 8e d8 89 d8 cd 15 72 .. 08 e4 75 .."; then ok=1; else ok=0; fi
check abios_int15_sets_es_and_ramext_ds "$ok" "expected 1e 06 0e 07 8b 3e .. a1 .. 8b 1e .. 8e d8 89 d8 cd 15 72 .. 08 e4 75 .."

# push_pop_segreg_and_callf_encode_correctly: push es/cs/ss/ds = 06/0E/16/1E,
# pop es/ss/ds = 07/17/1F, `callf [mem]` = FF 1E disp16, `callf cs:[mem]` = 2E FF 1E disp16.
cat >asmtest.c <<'EOF'
int ptr;
void foo() {
    asm {
        push es
        push cs
        push ss
        push ds
        pop es
        pop ss
        pop ds
        callf [g_ptr]
        callf cs:[g_ptr]
    }
}
int main() {
    foo();
    return 0;
}
EOF
"$RCC" --target=8086-dos --format=raw --out=asmtest.bin asmtest.c >/dev/null
got="$(od -An -tx1 asmtest.bin | tr -d ' \n')"
case "$got" in
    *060e161e07171fff1e????2eff1e*) ok=1 ;;
    *) ok=0 ;;
esac
check push_pop_segreg_and_callf_encode_correctly "$ok" "expected 06 0e 16 1e 07 17 1f ff 1e ?? ?? 2e ff 1e, got $got"

# pop_cs_is_rejected: `pop cs` is not an 8086 instruction.
cat >popcs.c <<'EOF'
void foo() {
    asm {
        pop cs
    }
}
int main() {
    foo();
    return 0;
}
EOF
if "$RCC" --target=8086-dos --format=raw --out=popcs.bin popcs.c >popcs.out 2>&1; then
    ok=0
else
    ok=1
fi
[ -f popcs.bin ] && ok=0
check pop_cs_is_rejected "$ok" "expected a compile failure and no output file for 'pop cs'"

# Builds $1.c against abios.o/msdos.o, runs it under DOSBox-X and reports one check per
# RESULT.BIN byte, named by the remaining arguments in order.
run_mock() {
    local name="$1"
    shift
    local out
    out="$("$RCC" --target=8086-dos --format=coff --out="$name.o" "$name.c" 2>&1)"
    if [ -n "$out" ]; then
        check "${name}_builds_with_no_warnings" 0 "$out"
    fi
    "$RCC" --link --target=8086-dos --format=raw --out=mock.com "$name.o" abios.o msdos.o >/dev/null
    rm -f RESULT.BIN
    dosbox-x -c "mount c ." -c "c:" -c "mock.com" -c "exit" \
        -silent -exit -time-limit 20 -noconfig -fastlaunch -nogui -nomenu >/dev/null 2>&1 || true
    local bytes=()
    if [ -f RESULT.BIN ]; then
        read -r -a bytes <<<"$(od -An -tu1 -v RESULT.BIN | tr '\n' ' ')"
    fi
    if [ "${#bytes[@]}" -ne "$#" ]; then
        check "${name}_result_count" 0 "expected $# results, got ${#bytes[@]} (program crashed or hung?)"
    fi
    local i=0
    for label in "$@"; do
        [ "${bytes[$i]:-0}" = "1" ] && ok=1 || ok=0
        check "$label" "$ok" "check $i of $name.c failed"
        i=$((i + 1))
    done
}

run_mock init_test \
    mock_init_returns_ok \
    mock_int15_gets_ram_extension_terminator \
    mock_every_init_table_entry_initialized \
    mock_multi_lid_entry_gets_count_and_first_lid \
    mock_last_entry_gets_running_lid \
    mock_init_routine_gets_anchor_in_ds \
    mock_anchor_offset0_is_cda_start \
    mock_cda_header_and_data_pointer_count \
    mock_data_pointer0_translated_to_real_mode \
    mock_data_pointer1_translated_to_real_mode \
    mock_lid_lookup_internal_and_video \
    mock_lid_lookup_multi_lid_device \
    mock_failed_init_and_patch_not_usable \
    mock_lid_lookup_and_rb_length \
    mock_failed_init_entry_nulled \
    mock_patch_entry_pointers_null \
    mock_lid_slots_at_8k_share_ftt \
    mock_ping_reaches_matching_device_block \
    mock_ping_request_block_header \
    mock_ping_reply_accessors \
    mock_reserved_inputs_zeroed_between_requests \
    mock_error_return_code_keeps_16_bits \
    mock_unusable_lid_refused_without_call \
    mock_oversized_request_block_refused \
    mock_keyboard_video_available

run_mock request_test \
    mock_wrappers_init_ok \
    video_read_params \
    video_set_mode \
    video_rom_fonts_pointer \
    video_save_env \
    video_restore_env \
    video_alpha_load \
    video_enhanced_alpha_load \
    video_read_color_block \
    video_write_color_block \
    video_select_char_blocks \
    video_read_palette \
    video_write_palette \
    video_read_color \
    video_write_color \
    rtc_read_params \
    rtc_set_24_hour \
    rtc_cancel_interrupts \
    rtc_read_time_date \
    rtc_write_time_date \
    system_a20_enable_disable \
    system_speaker \
    nmi_enable_disable \
    nvram_read_params \
    nvram_read_logical_and_physical_pointers \
    nvram_write_logical_pointer_only \
    nvram_recompute_checksum \
    dma_read_params \
    dma_allocate_deallocate_disable \
    dma_status \
    dma_abort \
    dma_mem_to_io \
    dma_io_to_mem_and_verify \
    pos_read_stored \
    pos_write_stored \
    pos_dynamic \
    kbdsec_max_password \
    kbdsec_enable \
    kbdsec_write_password \
    kbdsec_write_bytes \
    generic_request_returns_service_code

exit $fail
