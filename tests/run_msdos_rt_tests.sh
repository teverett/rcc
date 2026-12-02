#!/usr/bin/env bash
# Tests src/rt/msdos/, the INT 21h runtime library for --target=8086-dos.
# - build, link and byte checks of the library;
# - tests/msdos/*_test.c, which run under DOSBox-X. Each program writes one byte per check
#   (1 = pass) to RESULT.BIN; console_test also has its redirected standard output checked.
#
# Usage: tests/run_msdos_rt_tests.sh [path/to/rcc]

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

MSDOS_DIR="$ROOT_DIR/src/rt/msdos"

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$MSDOS_DIR/msdos.h" "$MSDOS_DIR/msdos.c" "$SCRIPT_DIR"/msdos/*.c "$SCRIPT_DIR"/msdos/*.h .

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

# msdos_lib_builds_with_no_warnings
out="$("$RCC" --target=8086-dos --format=coff --out=msdos.o msdos.c 2>&1)"
[ -z "$out" ] && [ -f msdos.o ] && ok=1 || ok=0
check msdos_lib_builds_with_no_warnings "$ok" "expected clean build, got: $out"

# msdos_client_program_links: every public function resolves.
cat >client.c <<'EOF'
#include "msdos.h"

char buf[64];

int main() {
    int a;
    long l;
    unsigned int s;
    dos_putchar('x');
    dos_puts("x");
    dos_print("x");
    a = dos_getchar() + dos_getch() + dos_getch_raw() + dos_gets(&buf[0], 10) + dos_kbhit();
    a = a + dos_direct_input();
    dos_direct_output('x');
    dos_flush_input();
    a = a + dos_aux_getchar();
    dos_aux_putchar('x');
    dos_printer_putchar('x');
    dos_buf_set(0, dos_buf_get(1));
    a = dos_create("X", 0) + dos_open("X", 0) + dos_close(5) + dos_read(5, 1) + dos_write(5, 1);
    a = a + dos_delete("X") + dos_rename("X", "Y") + dos_seek(5, 0, 0);
    l = dos_seek_long(5, 0L, 0);
    a = a + dos_get_attr("X") + dos_set_attr("X", DOS_ATTR_ARCHIVE);
    a = a + dos_get_ftime(5) + dos_set_ftime(5, 0, 0) + dos_ftime_time() + dos_ftime_date();
    a = a + dos_dup(5) + dos_dup2(5, 6) + dos_ioctl_get_info(5) + dos_ioctl_info();
    a = a + dos_find_first("*.*", 0) + dos_find_next() + dos_find_attr() + dos_find_time() + dos_find_date();
    dos_find_name(&buf[0]);
    l = l + dos_find_size();
    a = a + dos_mkdir("X") + dos_rmdir("X") + dos_chdir("X") + dos_getcwd(0, &buf[0]);
    a = a + dos_get_drive() + dos_set_drive(2);
    dos_disk_reset();
    a = a + dos_disk_free(0) + dos_disk_sectors_per_cluster() + dos_disk_free_clusters()
        + dos_disk_bytes_per_sector() + dos_disk_total_clusters();
    a = a + dos_date_year() + dos_date_month() + dos_date_day() + dos_date_weekday();
    a = a + dos_time_hour() + dos_time_minute() + dos_time_second() + dos_time_hundredths();
    a = a + dos_set_date(2000, 1, 1) + dos_set_time(1, 2, 3, 4);
    a = a + dos_version_major() + dos_version_minor() + dos_get_break() + dos_get_verify();
    dos_set_break(1);
    dos_set_verify(1);
    dos_get_vector(0x21);
    dos_set_vector(0x66, dos_vector_segment(), dos_vector_offset());
    a = a + dos_cmdline_len() + dos_cmdline_char(0);
    a = a + dos_exec("X.COM", "") + dos_exec_exit_code() + dos_exec_exit_type();
    s = dos_cs() + dos_alloc(1);
    a = a + dos_shrink_program() + dos_free(s) + dos_resize(s, 2) + dos_mem_error() + dos_mem_largest();
    a = a + dos_far_peek(s, 0) + dos_far_peekw(s, 0);
    dos_far_poke(s, 0, 1);
    dos_far_pokew(s, 0, 1);
    dos_far_read(&buf[0], s, 0, 4);
    dos_far_write(s, 0, &buf[0], 4);
    a = a + dos_env_segment() + dos_getenv("PATH", &buf[0], 63);
    dos_exit(a + l);
    return 0;
}
EOF
out="$("$RCC" --target=8086-dos --format=coff --out=client.o client.c 2>&1)"
"$RCC" --link --target=8086-dos --format=raw --out=client.com client.o msdos.o >/dev/null
[ -z "$out" ] && [ -s client.com ] && ok=1 || ok=0
check msdos_client_program_links "$ok" "expected a clean compile and a nonempty client.com, got: $out"

hex="$(od -An -tx1 -v client.com | tr -d '\n' | tr -s ' ')"

# msdos_aux_printer_bytes: AUX/PRN output put the character in DL and AH = 04h/05h
# (mov dl,[mem]; mov ah,n; int 21h); AUX input is AH = 03h with AL zero-extended.
# These can't run under DOSBox-X without a serial port or printer attached.
if echo "$hex" | grep -q -E "8a 16 .. .. b4 04 cd 21" \
    && echo "$hex" | grep -q -E "8a 16 .. .. b4 05 cd 21" \
    && echo "$hex" | grep -q -E "b4 03 cd 21 b4 00 a3"; then ok=1; else ok=0; fi
check msdos_aux_printer_bytes "$ok" "expected 8a 16 ?? ?? b4 04/05 cd 21 and b4 03 cd 21 b4 00 a3"

# msdos_far_access_uses_es_override: dos_far_peek()/poke() load ES and use 26-prefixed
# moves (mov al,es:[bx] = 26 8a 07; mov es:[bx],al = 26 88 07).
if echo "$hex" | grep -q -E "8e c0 8b 1e .. .. 26 8a 07" \
    && echo "$hex" | grep -q -E "26 88 07"; then ok=1; else ok=0; fi
check msdos_far_access_uses_es_override "$ok" "expected 8e c0 8b 1e ?? ?? 26 8a 07 and 26 88 07"

# msdos_exec_restores_stack_through_cs: INT 21h/4Bh is followed by cli; mov bx,cs;
# mov ss,bx; mov sp,cs:[saved]; sti (DOS 2.x destroys SS:SP across EXEC).
if echo "$hex" | grep -q -E "b8 00 4b cd 21 fa 8c cb 8e d3 2e 8b 26 .. .. fb"; then ok=1; else ok=0; fi
check msdos_exec_restores_stack_through_cs "$ok" "expected b8 00 4b cd 21 fa 8c cb 8e d3 2e 8b 26 ?? ?? fb"

# Builds $1.c against msdos.o and links it to $2.
build() {
    local out
    out="$("$RCC" --target=8086-dos --format=coff --out="$1.o" "$1.c" 2>&1)"
    if [ -n "$out" ]; then
        check "${1}_builds_with_no_warnings" 0 "$out"
    fi
    "$RCC" --link --target=8086-dos --format=raw --out="$2" "$1.o" msdos.o >/dev/null
}

# Program names avoid DOSBox-X shell built-ins (DIR, ...), which take precedence.
# Runs the DOS command line $2 (after any SET commands in $3) under DOSBox-X and reports
# one check per RESULT.BIN byte, named by the remaining arguments in order.
run_dos() {
    local name="$1" cmd="$2" pre="$3"
    shift 3
    rm -f RESULT.BIN
    local args=(-c "mount c ." -c "c:")
    if [ -n "$pre" ]; then
        args+=(-c "$pre")
    fi
    args+=(-c "$cmd" -c "exit")
    dosbox-x "${args[@]}" -silent -exit -time-limit 20 -noconfig -fastlaunch -nogui -nomenu \
        >/dev/null 2>&1 || true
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

build console_test contest.com
printf 'ABChello\rXYZ' >IN.TXT
run_dos console_test "contest.com < IN.TXT > OUT.TXT" "" \
    console_kbhit_sees_redirected_input \
    console_getchar_01h \
    console_getch_08h \
    console_getch_raw_07h \
    console_gets_0ah_length \
    console_gets_0ah_text \
    console_direct_input_06h \
    console_getch_after_direct_input \
    console_getch_raw_last_char
out_txt="$(cat OUT.TXT 2>/dev/null || true)"
case "$out_txt" in *"[pc]"*) ok=1 ;; *) ok=0 ;; esac
check console_putchar_02h_output "$ok" "expected [pc] in stdout, got: $out_txt"
case "$out_txt" in *"[puts]"*) ok=1 ;; *) ok=0 ;; esac
check console_puts_output "$ok" "expected [puts] in stdout, got: $out_txt"
case "$out_txt" in *"[print]"*) ok=1 ;; *) ok=0 ;; esac
case "$out_txt" in *tail*) ok=0 ;; esac
check console_print_09h_stops_at_dollar "$ok" "expected [print] and no 'tail' in stdout, got: $out_txt"
case "$out_txt" in *"[do]"*) ok=1 ;; *) ok=0 ;; esac
check console_direct_output_06h "$ok" "expected [do] in stdout, got: $out_txt"

build file_test filetest.com
run_dos file_test "filetest.com" "" \
    file_create_returns_handle \
    file_write_count \
    file_seek_from_end \
    file_seek_long_from_end \
    file_seek_long_from_start \
    file_seek_long_past_64k \
    file_seek_long_negative_relative \
    file_ioctl_disk_file \
    file_ioctl_stdout_is_device \
    file_ioctl_bad_handle \
    file_dup_returns_new_handle \
    file_dup_shares_file_pointer \
    file_dup_close \
    file_dup_bad_handle \
    file_dup2_redirects_handle \
    file_set_ftime \
    file_close_after_write \
    file_open_read \
    file_get_ftime_round_trip \
    file_get_ftime_bad_handle \
    file_read_content \
    file_read_at_eof \
    file_seek_then_read \
    file_close_twice_fails \
    file_get_attr_normal \
    file_set_attr_readonly \
    file_get_attr_readonly \
    file_open_readonly_for_write_fails \
    file_clear_readonly \
    file_get_attr_missing \
    file_rename \
    file_open_renamed_away_fails \
    file_rename_missing_fails \
    file_delete \
    file_delete_twice_fails \
    file_open_missing_fails

build dir_test dirtest.com
run_dos dir_test "dirtest.com" "" \
    dir_get_drive \
    dir_set_drive_counts_drives \
    dir_drive_unchanged \
    dir_disk_free \
    dir_disk_free_geometry \
    dir_disk_free_clusters \
    dir_disk_free_invalid_drive \
    dir_getcwd_root \
    dir_mkdir \
    dir_mkdir_existing_fails \
    dir_chdir \
    dir_getcwd_subdir \
    dir_getcwd_explicit_drive \
    dir_chdir_missing_fails \
    dir_find_first \
    dir_find_first_next_count \
    dir_find_sizes \
    dir_find_next_after_end \
    dir_find_first_no_match \
    dir_find_attr_and_date \
    dir_find_keeps_command_tail \
    dir_chdir_parent \
    dir_find_directory_with_attr \
    dir_find_directory_needs_attr \
    dir_rmdir \
    dir_rmdir_missing_fails

build child child.com
build sys_test systest.com
run_dos sys_test "systest.com HELLO WORLD" "set RCCTEST=HELLO" \
    sys_cmdline_len \
    sys_cmdline_chars \
    sys_version_major \
    sys_version_minor \
    sys_break_on \
    sys_break_off \
    sys_verify_on \
    sys_verify_off \
    sys_get_date_ranges \
    sys_get_date_day_weekday \
    sys_get_time_ranges \
    sys_set_date \
    sys_set_date_reads_back \
    sys_set_date_invalid \
    sys_set_time_reads_back \
    sys_set_time_invalid \
    sys_far_peek_own_psp \
    sys_far_peekw_int20 \
    sys_get_vector_21h \
    sys_get_vector_matches_ivt \
    sys_set_vector \
    sys_restore_vector \
    sys_shrink_program \
    sys_alloc \
    sys_far_poke_peek \
    sys_far_write_read \
    sys_resize \
    sys_alloc_too_large \
    sys_resize_too_large \
    sys_free \
    sys_free_not_a_block_fails \
    sys_env_segment \
    sys_getenv \
    sys_getenv_prefix_no_match \
    sys_getenv_missing \
    sys_getenv_truncates \
    sys_exec_child \
    sys_exec_exit_code \
    sys_exec_empty_args \
    sys_exec_missing \
    sys_getenv_after_exec

exit $fail
