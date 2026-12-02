#!/usr/bin/env bash
# Exercises src/rt/pcbios/pcbios.c's public functions for real under DOSBox-X's own BIOS
# emulation (`INT 10h`/`INT 13h`/`INT 16h`) - no bootable image of any kind is built here or
# anywhere else in this project (see docs/known-bugs.md's `8086`/`8088` entry): every test
# program below is an ordinary MS-DOS `.com`, and DOSBox-X owns getting the CPU into real
# mode with a BIOS resident before it runs, the same way real MS-DOS would. Each test's
# result is read back from a file its own program writes via src/rt/msdos/'s `dos_create`/
# `dos_write` (not by capturing screen text, which DOSBox-X has no headless way to dump) -
# linking pcbios.lib and msdos.lib into the same program also doubles as a regression test
# that their globals (`pcbios_rt_w*` vs `rt_w*`) never collide.
#
# Every test program's own base filename is 8 characters or fewer: DOSBox-X's mounted
# drive is a classic DOS 8.3 short-filename volume, so `foo_bar_baz.com` would silently
# become `FOO_BAR~1.COM` on it - a longer, more "obvious" name here would just mean the
# `-c "name.com"` command below never finds the file it meant to run.
#
# Usage: tests/run_pcbios_tests.sh [path/to/rcc]

set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
RCC="$ROOT_DIR/build/bin/rcc"
for arg in "$@"; do
    case "$arg" in
        *) RCC="$arg" ;;
    esac
done
# Absolute, since this script cd's into a per-test tmpdir below.
RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename "$RCC")"

if [ ! -x "$RCC" ]; then
    echo "rcc binary not found at $RCC - build it first ('make')" >&2
    exit 1
fi
if ! command -v dosbox-x >/dev/null 2>&1; then
    echo "dosbox-x not found - install it (e.g. 'brew install dosbox-x' or 'apt-get install dosbox-x')" >&2
    exit 1
fi

PCBIOS_DIR="$ROOT_DIR/src/rt/pcbios"
MSDOS_DIR="$ROOT_DIR/src/rt/msdos"

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT
cd "$tmpdir"
cp "$PCBIOS_DIR/pcbios.h" "$PCBIOS_DIR/pcbios.c" .
cp "$MSDOS_DIR/msdos.h" "$MSDOS_DIR/msdos.c" .
"$RCC" --target=8086-dos --format=coff --out=pcbios.o pcbios.c >/dev/null
"$RCC" --target=8086-dos --format=coff --out=msdos.o msdos.c >/dev/null

fail=0

# Reads back the single byte $1's own test program wrote via dos_create()/dos_write().
read_byte() {
    if [ ! -f "$1" ]; then
        echo "(missing - program crashed or never reached the write)"
        return 0
    fi
    od -An -tu1 "$1" | tr -d ' \n'
}

# True iff $1 is read_byte()'s own plain-digits form, not its "(missing - ...)"
# placeholder - guards every arithmetic/`-gt` use of a read_byte() result below from
# crashing under `set -u` (bash's arithmetic context treats a non-numeric word as a
# variable name to expand, which errors out on the placeholder's own words).
is_num() {
    case "$1" in
        ''|*[!0-9]*) return 1 ;;
        *) return 0 ;;
    esac
}

write_byte_helper_c='
void write_byte(char *name, unsigned char v) {
    int h;
    h = dos_create(name, 0);
    dos_buf_set(0, v);
    dos_write(h, 1);
    dos_close(h);
}
'

# Builds $1.c, links it against pcbios.o/msdos.o into $1.com, and runs it headlessly under
# DOSBox-X (mounting this tmpdir as drive C: - see dosbox-x's own `-c`/`-silent`/`-exit`
# flags, which need no display and exit on their own once AUTOEXEC's commands finish).
run_com() {
    local name="$1"
    "$RCC" --target=8086-dos --format=coff --out="$name.o" "$name.c" >/dev/null
    "$RCC" --link --target=8086-dos --format=raw --out="$name.com" "$name.o" pcbios.o msdos.o >/dev/null
    dosbox-x -c "mount c ." -c "c:" -c "$name.com" -c "exit" \
        -silent -exit -time-limit 20 -noconfig -fastlaunch -nogui -nomenu >/dev/null 2>&1
}

check() {
    local label="$1" ok="$2" detail="$3"
    if [ "$ok" = "1" ]; then
        echo "PASS $label"
    else
        echo "FAIL $label: $detail"
        fail=1
    fi
}

# pcbios_putchar_writes_char_to_screen: pcbios_putchar() at a known cursor position, then
# read the same cell back via INT 10h/08h (pcbios_peek_char()) - proves the BIOS teletype
# call actually changed video memory, not just that it didn't crash.
rm -f out.bin
cat >pchar.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    pcbios_clear_screen();
    pcbios_set_cursor(5, 10);
    pcbios_putchar('Q');
    pcbios_set_cursor(5, 10);
    write_byte("out.bin", pcbios_peek_char());
    pcbios_exit(0);
    return 0;
}
EOF
run_com pchar
got="$(read_byte out.bin)"
[ "$got" = "81" ] && ok=1 || ok=0
check pcbios_putchar_writes_char_to_screen "$ok" "expected 81 ('Q'), got $got"

# pcbios_write_attr_writes_char_and_attr: pcbios_write_attr() sets both the character and
# its attribute byte at the cursor without moving it - read both back via
# pcbios_peek_char()/pcbios_peek_attr().
rm -f ch.bin attr.bin
cat >wattr.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    pcbios_clear_screen();
    pcbios_set_cursor(3, 7);
    pcbios_write_attr('Z', 30, 1);
    pcbios_set_cursor(3, 7);
    write_byte("ch.bin", pcbios_peek_char());
    write_byte("attr.bin", pcbios_peek_attr());
    pcbios_exit(0);
    return 0;
}
EOF
run_com wattr
got_ch="$(read_byte ch.bin)"
got_attr="$(read_byte attr.bin)"
[ "$got_ch" = "90" ] && [ "$got_attr" = "30" ] && ok=1 || ok=0
check pcbios_write_attr_writes_char_and_attr "$ok" "expected char=90 ('Z') attr=30, got char=$got_ch attr=$got_attr"

# pcbios_cursor_set_get_roundtrip: pcbios_set_cursor() followed by pcbios_cursor_row()/
# pcbios_cursor_col() reports back the same position - exercises the dh/dl packing and
# extraction (row*256+col going in, /256 and truncating return coming out) independently
# of any character/attribute I/O.
rm -f row.bin col.bin
cat >curs.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    pcbios_set_cursor(12, 40);
    write_byte("row.bin", pcbios_cursor_row());
    write_byte("col.bin", pcbios_cursor_col());
    pcbios_exit(0);
    return 0;
}
EOF
run_com curs
got_row="$(read_byte row.bin)"
got_col="$(read_byte col.bin)"
[ "$got_row" = "12" ] && [ "$got_col" = "40" ] && ok=1 || ok=0
check pcbios_cursor_set_get_roundtrip "$ok" "expected row=12 col=40, got row=$got_row col=$got_col"

# pcbios_haskey_false_when_idle: INT 16h/01h with nothing typed must report "no key
# waiting" - the one keyboard behavior this headless harness can exercise without a way to
# inject a real keystroke (pcbios_getchar()'s blocking read is compile/link-tested only -
# see examples/8086-pcxt/README.md).
rm -f out.bin
cat >hkey1.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    write_byte("out.bin", pcbios_haskey());
    pcbios_exit(0);
    return 0;
}
EOF
run_com hkey1
got="$(read_byte out.bin)"
[ "$got" = "0" ] && ok=1 || ok=0
check pcbios_haskey_false_when_idle "$ok" "expected 0, got $got"

# pcbios_haskey_idempotent: calling it three times in a row with nothing typed must never
# "consume" a phantom key or otherwise change its own answer.
rm -f out.bin
cat >hkey2.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    unsigned char a, b, c;
    a = pcbios_haskey();
    b = pcbios_haskey();
    c = pcbios_haskey();
    write_byte("out.bin", a + b + c);
    pcbios_exit(0);
    return 0;
}
EOF
run_com hkey2
got="$(read_byte out.bin)"
[ "$got" = "0" ] && ok=1 || ok=0
check pcbios_haskey_idempotent "$ok" "expected 0 (three 0 answers), got sum=$got"

# pcbios_disk_*_roundtrip (x2) both need a real, sector-addressable floppy image -
# DOSBox-X's own directory mount (used for every test above) is a virtual DOS filesystem,
# not something INT 13h can seek into by cylinder/head/sector, so these two go through
# `imgmount` instead of `mount`. `imgmake` only creates a blank data image (a 1.44MB
# floppy's usual geometry); nothing here ever writes a boot sector into it or anything
# else that would make it bootable.
disk_test() {
    local name="$1" cyl="$2" head="$3" sector="$4" label="$5"
    cat >"$name.c" <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    int i;
    unsigned char status, mismatch;

    i = 0;
    while (i < 512) {
        pcbios_buf_set(i, i & 255);
        i = i + 1;
    }
    status = pcbios_disk_write(0, $cyl, $head, $sector);
    if (status != 0) {
        pcbios_disk_reset(0);
        status = pcbios_disk_write(0, $cyl, $head, $sector);
    }
    write_byte("wstat.bin", status);

    i = 0;
    while (i < 512) {
        pcbios_buf_set(i, 0);
        i = i + 1;
    }
    status = pcbios_disk_read(0, $cyl, $head, $sector);
    if (status != 0) {
        pcbios_disk_reset(0);
        status = pcbios_disk_read(0, $cyl, $head, $sector);
    }
    write_byte("rstat.bin", status);

    mismatch = 0;
    i = 0;
    while (i < 512) {
        if (pcbios_buf_get(i) != (i & 255)) mismatch = 1;
        i = i + 1;
    }
    write_byte("cmp.bin", mismatch);
    pcbios_exit(0);
    return 0;
}
EOF
    "$RCC" --target=8086-dos --format=coff --out="$name.o" "$name.c" >/dev/null
    "$RCC" --link --target=8086-dos --format=raw --out="$name.com" "$name.o" pcbios.o msdos.o >/dev/null
    rm -f flop.img wstat.bin rstat.bin cmp.bin
    dosbox-x -c "imgmake flop.img -t fd_1440" -c "imgmount 0 flop.img -t floppy" \
        -c "mount c ." -c "c:" -c "$name.com" -c "exit" \
        -silent -exit -time-limit 20 -noconfig -fastlaunch -nogui -nomenu >/dev/null 2>&1

    local wstat rstat cmp ok
    wstat="$(read_byte wstat.bin)"
    rstat="$(read_byte rstat.bin)"
    cmp="$(read_byte cmp.bin)"
    [ "$wstat" = "0" ] && [ "$rstat" = "0" ] && [ "$cmp" = "0" ] && ok=1 || ok=0
    check "$label" "$ok" "write status=$wstat read status=$rstat mismatch=$cmp (0/0/0 expected)"
}

# cyl=0/head=0/sector=1: the simplest case (also the one that first surfaced INT 13h
# status 6, "disk changed", on the read right after the write - see pcbios.h's own
# pcbios_disk_read() comment; the test retries once after a reset, which is exactly the
# documented recovery, not a bug being masked).
disk_test dsk1 0 0 1 pcbios_disk_write_read_roundtrip
# cyl=1/head=1/sector=5: nonzero in every field, to exercise pcbios_disk_read()/
# pcbios_disk_write()'s own `cyl*256+sector`/`head*256+drive` packing beyond the all-zero
# case above.
disk_test dsk2 1 1 5 pcbios_disk_nonzero_chs_roundtrip

# pcbios_write_char_leaves_attribute_alone: unlike pcbios_write_attr(), pcbios_write_char()
# must not touch whatever attribute byte is already on screen.
rm -f out.bin
cat >wchar.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    pcbios_clear_screen();
    pcbios_set_cursor(4, 4);
    pcbios_write_attr('X', 50, 1);
    pcbios_set_cursor(4, 4);
    pcbios_write_char('Y', 1);
    pcbios_set_cursor(4, 4);
    write_byte("out.bin", pcbios_peek_attr());
    pcbios_exit(0);
    return 0;
}
EOF
run_com wchar
got="$(read_byte out.bin)"
[ "$got" = "50" ] && ok=1 || ok=0
check pcbios_write_char_leaves_attribute_alone "$ok" "expected attr=50 unchanged, got $got"

# pcbios_video_mode_columns_page_defaults: the BIOS's own default 80x25 text mode (3),
# 80 columns, page 0 - set explicitly rather than assumed, then read back via INT 10h/0Fh.
rm -f mode.bin cols.bin page.bin
cat >vmode.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    pcbios_set_mode(3);
    write_byte("mode.bin", pcbios_get_video_mode());
    write_byte("cols.bin", pcbios_get_video_columns());
    write_byte("page.bin", pcbios_get_video_page());
    pcbios_exit(0);
    return 0;
}
EOF
run_com vmode
got_mode="$(read_byte mode.bin)"
got_cols="$(read_byte cols.bin)"
got_page="$(read_byte page.bin)"
[ "$got_mode" = "3" ] && [ "$got_cols" = "80" ] && [ "$got_page" = "0" ] && ok=1 || ok=0
check pcbios_video_mode_columns_page_defaults "$ok" "expected mode=3 cols=80 page=0, got mode=$got_mode cols=$got_cols page=$got_page"

# pcbios_write_string_writes_chars_and_attr: INT 10h/13h's own BP-pointer call - also
# regression-tests that pcbios_write_string() saves/restores bp (this dialect's own frame
# pointer - see pcbios.c's own comment) around it, since a clobbered bp would corrupt
# every local variable access for the rest of main(), not just this one call.
rm -f ch.bin attr.bin
cat >wstr.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    int marker;
    marker = 42;
    pcbios_clear_screen();
    pcbios_write_string(6, 6, 20, "HI", 2);
    pcbios_set_cursor(6, 6);
    write_byte("ch.bin", pcbios_peek_char());
    write_byte("attr.bin", pcbios_peek_attr());
    write_byte("mark.bin", marker);
    pcbios_exit(0);
    return 0;
}
EOF
run_com wstr
got_ch="$(read_byte ch.bin)"
got_attr="$(read_byte attr.bin)"
got_mark="$(read_byte mark.bin)"
[ "$got_ch" = "72" ] && [ "$got_attr" = "20" ] && [ "$got_mark" = "42" ] && ok=1 || ok=0
check pcbios_write_string_writes_chars_and_attr "$ok" "expected char=72 ('H') attr=20 mark=42, got char=$got_ch attr=$got_attr mark=$got_mark"

# pcbios_pixel_write_read_roundtrip: INT 10h/0Ch written, then INT 10h/0Dh read back, in a
# CGA graphics mode (4).
rm -f out.bin
cat >pixel.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    pcbios_set_mode(4);
    pcbios_write_pixel(20, 30, 3);
    write_byte("out.bin", pcbios_read_pixel(20, 30));
    pcbios_exit(0);
    return 0;
}
EOF
run_com pixel
got="$(read_byte out.bin)"
[ "$got" = "3" ] && ok=1 || ok=0
check pcbios_pixel_write_read_roundtrip "$ok" "expected 3, got $got"

# pcbios_memory_size_kb_plausible: INT 12h's own base-memory size, in KB - must be
# positive and no more than the 640KB conventional-memory ceiling every PC/XT-class BIOS
# enforces (real hardware and every BIOS emulator alike).
rm -f lo.bin hi.bin
cat >memsz.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    int kb;
    kb = pcbios_memory_size_kb();
    write_byte("lo.bin", kb & 255);
    write_byte("hi.bin", (kb / 256) & 255);
    pcbios_exit(0);
    return 0;
}
EOF
run_com memsz
got_lo="$(read_byte lo.bin)"
got_hi="$(read_byte hi.bin)"
if is_num "$got_lo" && is_num "$got_hi"; then
    kb=$((got_hi * 256 + got_lo))
    [ "$kb" -gt 0 ] && [ "$kb" -le 640 ] && ok=1 || ok=0
else
    kb="(missing - program crashed or never reached the write)"
    ok=0
fi
check pcbios_memory_size_kb_plausible "$ok" "expected 1-640, got $kb"

# pcbios_key_shift_status_idle: like pcbios_haskey_false_when_idle, nothing typed means
# every shift/toggle bit (INT 16h/02h) must read back as 0 under this headless harness.
# Named "shkey", not "shift" - "shift" is DOS's own internal batch command, which
# COMMAND.COM runs instead of a same-named external .com ever being launched at all.
rm -f out.bin
cat >shkey.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    write_byte("out.bin", pcbios_key_shift_status());
    pcbios_exit(0);
    return 0;
}
EOF
run_com shkey
got="$(read_byte out.bin)"
[ "$got" = "0" ] && ok=1 || ok=0
check pcbios_key_shift_status_idle "$ok" "expected 0, got $got"

# pcbios_rtc_time_set_get_roundtrip / pcbios_rtc_date_set_get_roundtrip: INT 1Ah/03h-05h
# write the real motherboard RTC, INT 1Ah/02h-04h read it back - every field packed BCD.
rm -f hr.bin mn.bin sc.bin st.bin
cat >rtctime.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    unsigned char status;
    pcbios_set_rtc_time(0x08, 0x15, 0x30, 0);
    status = pcbios_get_rtc_time();
    write_byte("st.bin", status);
    write_byte("hr.bin", pcbios_rtc_hour_bcd());
    write_byte("mn.bin", pcbios_rtc_minute_bcd());
    write_byte("sc.bin", pcbios_rtc_second_bcd());
    pcbios_exit(0);
    return 0;
}
EOF
run_com rtctime
got_st="$(read_byte st.bin)"
got_hr="$(read_byte hr.bin)"
got_mn="$(read_byte mn.bin)"
[ "$got_st" = "0" ] && [ "$got_hr" = "8" ] && [ "$got_mn" = "21" ] && ok=1 || ok=0
check pcbios_rtc_time_set_get_roundtrip "$ok" "expected status=0 hour_bcd=8(0x08) min_bcd=21(0x15), got status=$got_st hour=$got_hr min=$got_mn"

rm -f ce.bin yr.bin mo.bin da.bin st.bin
cat >rtcdate.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    unsigned char status;
    pcbios_set_rtc_date(0x20, 0x26, 0x03, 0x11);
    status = pcbios_get_rtc_date();
    write_byte("st.bin", status);
    write_byte("ce.bin", pcbios_rtc_century_bcd());
    write_byte("yr.bin", pcbios_rtc_year_bcd());
    write_byte("mo.bin", pcbios_rtc_month_bcd());
    write_byte("da.bin", pcbios_rtc_day_bcd());
    pcbios_exit(0);
    return 0;
}
EOF
run_com rtcdate
got_st="$(read_byte st.bin)"
got_mo="$(read_byte mo.bin)"
got_da="$(read_byte da.bin)"
[ "$got_st" = "0" ] && [ "$got_mo" = "3" ] && [ "$got_da" = "17" ] && ok=1 || ok=0
check pcbios_rtc_date_set_get_roundtrip "$ok" "expected status=0 month_bcd=3(0x03) day_bcd=17(0x11), got status=$got_st month=$got_mo day=$got_da"

# pcbios_disk_get_params_reports_plausible_geometry / pcbios_disk_verify_after_write:
# both need the same real, sector-addressable floppy image disk_test() uses (imgmount,
# not the directory mount every test above runs under).
rm -f cl.bin ch.bin hd.bin sp.bin dc.bin wst.bin vst.bin
cat >dparm.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_byte_helper_c
int main() {
    int cyl;
    unsigned char status;

    status = pcbios_disk_get_params(0);
    write_byte("st.bin", status);
    cyl = pcbios_disk_cylinders();
    write_byte("cl.bin", cyl & 255);
    write_byte("ch.bin", (cyl / 256) & 255);
    write_byte("hd.bin", pcbios_disk_heads());
    write_byte("sp.bin", pcbios_disk_sectors_per_track());
    write_byte("dc.bin", pcbios_disk_count());

    status = pcbios_disk_write(0, 0, 0, 3);
    if (status != 0) {
        pcbios_disk_reset(0);
        status = pcbios_disk_write(0, 0, 0, 3);
    }
    write_byte("wst.bin", status);
    status = pcbios_disk_verify(0, 0, 0, 3);
    if (status != 0) {
        pcbios_disk_reset(0);
        status = pcbios_disk_verify(0, 0, 0, 3);
    }
    write_byte("vst.bin", status);

    pcbios_exit(0);
    return 0;
}
EOF
"$RCC" --target=8086-dos --format=coff --out=dparm.o dparm.c >/dev/null
"$RCC" --link --target=8086-dos --format=raw --out=dparm.com dparm.o pcbios.o msdos.o >/dev/null
rm -f flop.img st.bin cl.bin ch.bin hd.bin sp.bin dc.bin wst.bin vst.bin
dosbox-x -c "imgmake flop.img -t fd_1440" -c "imgmount 0 flop.img -t floppy" \
    -c "mount c ." -c "c:" -c "dparm.com" -c "exit" \
    -silent -exit -time-limit 20 -noconfig -fastlaunch -nogui -nomenu >/dev/null 2>&1
got_st="$(read_byte st.bin)"
got_cl="$(read_byte cl.bin)"
got_ch="$(read_byte ch.bin)"
got_hd="$(read_byte hd.bin)"
got_sp="$(read_byte sp.bin)"
got_dc="$(read_byte dc.bin)"
if is_num "$got_ch" && is_num "$got_cl"; then
    cyl=$((got_ch * 256 + got_cl))
else
    cyl="(missing - program crashed or never reached the write)"
fi
[ "$got_st" = "0" ] && is_num "$cyl" && [ "$cyl" -gt 0 ] && [ "$got_hd" -gt 0 ] && [ "$got_sp" -gt 0 ] && [ "$got_dc" -gt 0 ] && ok=1 || ok=0
check pcbios_disk_get_params_reports_plausible_geometry "$ok" "expected status=0 and positive cyl/heads/sectors-per-track/count, got status=$got_st cyl=$cyl heads=$got_hd spt=$got_sp count=$got_dc"

got_wst="$(read_byte wst.bin)"
got_vst="$(read_byte vst.bin)"
[ "$got_wst" = "0" ] && [ "$got_vst" = "0" ] && ok=1 || ok=0
check pcbios_disk_verify_after_write "$ok" "expected write status=0 verify status=0, got write=$got_wst verify=$got_vst"

# Tests below write a sequence of 16-bit words to out.bin with w() and read them back with
# read_words() (space-separated decimal), one word per checked value.
write_words_helper_c='
int pcbios_test_h;
void w(unsigned int v) {
    dos_buf_set(0, v & 255);
    dos_buf_set(1, v / 256);
    dos_write(pcbios_test_h, 2);
}
'

read_words() {
    if [ ! -f "$1" ]; then
        echo "(missing - program crashed or never reached the write)"
        return 0
    fi
    od -An -tu2 -v "$1" | tr -s ' \n' ' ' | sed 's/^ //; s/ $//'
}

# Builds $1.c and runs it with a blank 1.44MB floppy image as drive A: and a blank
# 1000-cylinder, 2-head, 17-sector fixed-disk image (hd.img, no filesystem) as drive 0x80.
# Cylinders 256-1023 exercise the two cylinder bits INT 13h packs into the top of CL.
run_com_disks() {
    local name="$1"
    "$RCC" --target=8086-dos --format=coff --out="$name.o" "$name.c" >/dev/null
    "$RCC" --link --target=8086-dos --format=raw --out="$name.com" "$name.o" pcbios.o msdos.o >/dev/null
    rm -f flop.img hd.img
    python3 -c "open('hd.img', 'wb').truncate(1000 * 2 * 17 * 512)"
    dosbox-x -c "imgmake flop.img -t fd_1440" -c "imgmount 0 flop.img -t floppy" \
        -c "imgmount 2 hd.img -t hdd -fs none -size 512,17,2,1000" \
        -c "mount c ." -c "c:" -c "$name.com" -c "exit" \
        -silent -exit -time-limit 20 -noconfig -fastlaunch -nogui -nomenu >/dev/null 2>&1
}

# Keyboard: INT 16h/05h puts a key in the BIOS buffer, so the read calls can be run for
# real without a typed keystroke.
rm -f out.bin
cat >keys.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_words_helper_c
int main() {
    int i;
    unsigned char st;
    pcbios_test_h = dos_create("out.bin", 0);
    w(pcbios_store_key(0x3B00));
    w(pcbios_getkey());
    w(pcbios_store_key(0x1E61));
    w(pcbios_peekkey());
    w(pcbios_getchar());
    w(pcbios_peekkey());
    w(pcbios_store_key(0x48E0));
    w(pcbios_peekkey_ext());
    w(pcbios_getkey_ext());
    w(pcbios_peekkey_ext());
    w(pcbios_key_shift_status_ext());
    i = 0;
    st = 0;
    while (i < 20) {
        st = pcbios_store_key(0x1E61);
        if (st != 0) break;
        i = i + 1;
    }
    w(i);
    w(st);
    while (pcbios_peekkey() != 0) pcbios_getkey();
    pcbios_set_typematic(1, 12);
    w(pcbios_store_key(0x2C7A));
    w(pcbios_getkey());
    dos_close(pcbios_test_h);
    pcbios_exit(0);
    return 0;
}
EOF
run_com keys
set -- $(read_words out.bin) x x x x x x x x x x x x x x x x
[ "$1" = "0" ] && [ "$2" = "15104" ] && ok=1 || ok=0
check pcbios_store_key_getkey_roundtrip "$ok" "expected store=0 getkey=15104 (0x3B00, F1), got store=$1 getkey=$2"
[ "$3" = "0" ] && [ "$5" = "97" ] && ok=1 || ok=0
check pcbios_getchar_reads_stored_key "$ok" "expected store=0 getchar=97 ('a'), got store=$3 getchar=$5"
[ "$4" = "7777" ] && [ "$6" = "0" ] && ok=1 || ok=0
check pcbios_peekkey_does_not_consume "$ok" "expected peek=7777 (0x1E61) before the read and 0 after, got $4 then $6"
[ "$7" = "0" ] && [ "$8" = "18656" ] && [ "$9" = "18656" ] && [ "${10}" = "0" ] && ok=1 || ok=0
check pcbios_getkey_ext_reads_enhanced_key "$ok" "expected store=0 peek_ext=18656 getkey_ext=18656 (0x48E0) then peek_ext=0, got $7 $8 $9 ${10}"
[ "${11}" = "0" ] && ok=1 || ok=0
check pcbios_key_shift_status_ext_idle "$ok" "expected 0, got ${11}"
[ "${12}" = "15" ] && [ "${13}" = "1" ] && ok=1 || ok=0
check pcbios_store_key_reports_full_buffer "$ok" "expected 15 keys stored then status 1, got ${12} stored, status ${13}"
[ "${14}" = "0" ] && [ "${15}" = "11386" ] && ok=1 || ok=0
check pcbios_set_typematic_keeps_keyboard_working "$ok" "expected store=0 getkey=11386 (0x2C7A) after pcbios_set_typematic(), got ${14} ${15}"

# Video: cursor shape read-back, light pen, CGA background/palette (whose state the BIOS
# keeps at 0040:0066 - bits 0-4 background, bit 5 palette), graphics-mode teletype color,
# and an attribute byte with bit 7 set (blink).
rm -f out.bin
cat >video.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_words_helper_c
unsigned int cell_max() {
    int r, c;
    unsigned char m, p;
    m = 0;
    r = 0;
    while (r < 8) {
        c = 0;
        while (c < 8) {
            p = pcbios_read_pixel(r, c);
            if (p > m) m = p;
            c = c + 1;
        }
        r = r + 1;
    }
    return m;
}
int main() {
    int marker;
    marker = 42;
    pcbios_test_h = dos_create("out.bin", 0);
    pcbios_set_mode(3);
    pcbios_set_cursor_shape(2, 5);
    w(pcbios_cursor_shape_start());
    w(pcbios_cursor_shape_end());
    pcbios_set_cursor_shape(6, 7);
    w(pcbios_cursor_shape_start());
    w(pcbios_cursor_shape_end());
    w(pcbios_light_pen());
    w(marker);
    pcbios_set_background(0x11);
    w(dos_far_peek(0x40, 0x66) & 31);
    pcbios_set_palette(1);
    w(dos_far_peek(0x40, 0x66) & 63);
    pcbios_set_palette(0);
    w(dos_far_peek(0x40, 0x66) & 63);
    pcbios_clear_screen();
    pcbios_set_cursor(1, 1);
    pcbios_write_attr('A', 0x9E, 1);
    w(pcbios_peek_attr());
    w(pcbios_peek_char());
    pcbios_set_mode(4);
    pcbios_set_cursor(0, 0);
    pcbios_putchar_color('A', 3);
    w(cell_max());
    pcbios_set_mode(4);
    pcbios_set_cursor(0, 0);
    pcbios_putchar('A');
    w(cell_max());
    pcbios_set_mode(3);
    dos_close(pcbios_test_h);
    pcbios_exit(0);
    return 0;
}
EOF
run_com video
set -- $(read_words out.bin) x x x x x x x x x x x x x x
[ "$1" = "2" ] && [ "$2" = "5" ] && [ "$3" = "6" ] && [ "$4" = "7" ] && ok=1 || ok=0
check pcbios_cursor_shape_roundtrip "$ok" "expected 2/5 then 6/7, got $1/$2 then $3/$4"
[ "$5" = "0" ] && [ "$6" = "42" ] && ok=1 || ok=0
check pcbios_light_pen_not_triggered "$ok" "expected triggered=0 marker=42, got $5 $6"
[ "$7" = "17" ] && ok=1 || ok=0
check pcbios_set_background_sets_bios_color_byte "$ok" "expected 0040:0066 bits 0-4 = 17, got $7"
[ "$8" = "49" ] && [ "$9" = "17" ] && ok=1 || ok=0
check pcbios_set_palette_toggles_bios_palette_bit "$ok" "expected 0040:0066 = 49 then 17 (bit 5 set then clear), got $8 then $9"
[ "${10}" = "158" ] && [ "${11}" = "65" ] && ok=1 || ok=0
check pcbios_peek_attr_high_bit "$ok" "expected attr=158 (0x9E) char=65, got attr=${10} char=${11}"
[ "${12}" = "3" ] && ok=1 || ok=0
check pcbios_putchar_color_draws_in_color "$ok" "expected a color-3 pixel in the character cell, got max color ${12}"
[ "${13}" = "0" ] && ok=1 || ok=0
check pcbios_putchar_graphics_uses_color_zero "$ok" "expected every pixel in the cell to stay 0, got max color ${13}"

# Disk: 10-bit cylinders, disk type, format, seek/ready/recalibrate, and ES handling (each
# ES-using call must reach the library's buffer even when ES points elsewhere, and must
# leave ES as it found it).
rm -f out.bin
cat >disk2.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_words_helper_c
unsigned int es_after;
void fill(unsigned char v) {
    int i;
    i = 0;
    while (i < 512) {
        pcbios_buf_set(i, v);
        i = i + 1;
    }
}
int main() {
    int i;
    unsigned char st, mismatch;
    pcbios_test_h = dos_create("out.bin", 0);
    w(pcbios_disk_get_params(0x80));
    w(pcbios_disk_cylinders());
    w(pcbios_disk_heads());
    fill(0x44);
    w(pcbios_disk_write(0x80, 44, 1, 3));
    fill(0xAC);
    w(pcbios_disk_write(0x80, 300, 1, 3));
    fill(0xE8);
    w(pcbios_disk_write(0x80, 999, 0, 17));
    fill(0);
    w(pcbios_disk_read(0x80, 44, 1, 3));
    w(pcbios_buf_get(0));
    fill(0);
    w(pcbios_disk_read(0x80, 999, 0, 17));
    w(pcbios_buf_get(511));
    w(pcbios_disk_type(0));
    w(pcbios_disk_type(0x80));
    w(pcbios_disk_type_sectors_high());
    w(pcbios_disk_type_sectors_low());
    w(pcbios_disk_type(0x81));
    st = pcbios_disk_format_track(0, 5, 1, 18);
    if (st != 0) {
        pcbios_disk_reset(0);
        st = pcbios_disk_format_track(0, 5, 1, 18);
    }
    w(st);
    i = 0;
    while (i < 512) {
        pcbios_buf_set(i, (i * 7) & 255);
        i = i + 1;
    }
    st = pcbios_disk_write(0, 5, 1, 18);
    if (st != 0) {
        pcbios_disk_reset(0);
        st = pcbios_disk_write(0, 5, 1, 18);
    }
    w(st);
    fill(0);
    st = pcbios_disk_read(0, 5, 1, 18);
    if (st != 0) {
        pcbios_disk_reset(0);
        st = pcbios_disk_read(0, 5, 1, 18);
    }
    w(st);
    mismatch = 0;
    i = 0;
    while (i < 512) {
        if (pcbios_buf_get(i) != ((i * 7) & 255)) mismatch = 1;
        i = i + 1;
    }
    w(mismatch);
    w(pcbios_disk_format_track(1, 0, 0, 18) != 0);
    w(pcbios_disk_recalibrate(0x80));
    w(pcbios_disk_seek(0x81, 700, 1) != 0);
    w(pcbios_disk_ready(0x81) != 0);
    w(pcbios_disk_seek(0x80, 700, 1));
    w(pcbios_disk_ready(0x80));
    fill(0x5A);
    w(pcbios_disk_write(0x80, 2, 0, 1));
    fill(0);
    asm {
        push es
        mov ax, 0xB800
        mov es, ax
    }
    st = pcbios_disk_read(0x80, 2, 0, 1);
    asm {
        mov [g_es_after], es
        pop es
    }
    w(st);
    w(pcbios_buf_get(100));
    w(es_after);
    pcbios_set_mode(3);
    asm {
        push es
        mov ax, 0xB800
        mov es, ax
    }
    pcbios_write_string(2, 2, 7, "Q", 1);
    asm {
        mov [g_es_after], es
        pop es
    }
    pcbios_set_cursor(2, 2);
    w(pcbios_peek_char());
    w(es_after);
    dos_close(pcbios_test_h);
    pcbios_exit(0);
    return 0;
}
EOF
run_com_disks disk2
set -- $(read_words out.bin) x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x
[ "$1" = "0" ] && [ "$2" = "1000" ] && [ "$3" = "2" ] && ok=1 || ok=0
check pcbios_disk_cylinders_over_255 "$ok" "expected status=0 cylinders=1000 heads=2, got status=$1 cylinders=$2 heads=$3"
[ "$4" = "0" ] && [ "$5" = "0" ] && [ "$6" = "0" ] && [ "$7" = "0" ] && [ "$8" = "68" ] && [ "$9" = "0" ] && [ "${10}" = "232" ] && ok=1 || ok=0
check pcbios_disk_10bit_cylinder_readback "$ok" "expected writes 0/0/0, cyl 44 read 0/68 (not overwritten by cyl 300), cyl 999 read 0/232, got writes $4/$5/$6 cyl44 $7/$8 cyl999 $9/${10}"
hd_byte() {
    python3 -c "import sys; d=open('hd.img','rb').read(); c,h,s=map(int,sys.argv[1:]); print(d[((c*2+h)*17+s-1)*512])" "$@" 2>/dev/null || echo missing
}
b44="$(hd_byte 44 1 3)"
b300="$(hd_byte 300 1 3)"
b999="$(hd_byte 999 0 17)"
[ "$b44" = "68" ] && [ "$b300" = "172" ] && [ "$b999" = "232" ] && ok=1 || ok=0
check pcbios_disk_10bit_cylinder_lands_at_chs_offset "$ok" "expected image bytes 68/172/232 at C/H/S 44/1/3, 300/1/3, 999/0/17, got $b44/$b300/$b999"
[ "${11}" = "2" ] && [ "${12}" = "3" ] && [ "${13}" = "0" ] && [ "${14}" = "34000" ] && ok=1 || ok=0
check pcbios_disk_type_floppy_and_fixed "$ok" "expected floppy=2 fixed=3 sectors=0:34000, got ${11} ${12} ${13}:${14}"
[ "${15}" = "0" ] && ok=1 || ok=0
check pcbios_disk_type_missing_drive "$ok" "expected 0 for drive 0x81, got ${15}"
[ "${16}" = "0" ] && [ "${17}" = "0" ] && [ "${18}" = "0" ] && [ "${19}" = "0" ] && ok=1 || ok=0
check pcbios_disk_format_track_then_roundtrip "$ok" "expected format/write/read/mismatch 0/0/0/0, got ${16}/${17}/${18}/${19}"
[ "${20}" = "1" ] && ok=1 || ok=0
check pcbios_disk_format_track_missing_drive_fails "$ok" "expected a nonzero status for drive 1, got ${20}"
[ "${21}" = "0" ] && ok=1 || ok=0
check pcbios_disk_recalibrate_fixed_disk "$ok" "expected 0, got ${21}"
# DOSBox-X doesn't emulate INT 13h/0Ch or 10h (it answers every unimplemented INT 13h
# function with carry set and status 0xFF), so only the failure path is checkable here:
# a missing drive must report a nonzero status, and on drive 0x80 the emulator's own 0xFF
# must come back unchanged.
[ "${22}" = "1" ] && [ "${23}" = "1" ] && ok=1 || ok=0
check pcbios_disk_seek_ready_missing_drive_fail "$ok" "expected nonzero seek/ready status for drive 0x81, got ${22} ${23}"
[ "${24}" = "255" ] && [ "${25}" = "255" ] && ok=1 || ok=0
check pcbios_disk_seek_ready_return_bios_status "$ok" "expected DOSBox-X's status 255 from seek/ready on drive 0x80, got ${24} ${25}"
[ "${26}" = "0" ] && [ "${27}" = "0" ] && [ "${28}" = "90" ] && [ "${29}" = "47104" ] && ok=1 || ok=0
check pcbios_disk_read_ignores_and_keeps_caller_es "$ok" "expected write=0 read=0 byte=90 es=47104 (0xB800), got ${26} ${27} ${28} ${29}"
[ "${30}" = "81" ] && [ "${31}" = "47104" ] && ok=1 || ok=0
check pcbios_write_string_ignores_and_keeps_caller_es "$ok" "expected char=81 ('Q') es=47104 (0xB800), got ${30} ${31}"

# pcbios_print_screen: INT 05h runs to completion (0050:0000 is 0 or 0xFF, never 1 = still
# printing) and returns to the caller with its frame intact.
rm -f out.bin
cat >prtsc.c <<EOF
#include "pcbios.h"
#include "msdos.h"
$write_words_helper_c
int main() {
    int marker;
    marker = 42;
    pcbios_test_h = dos_create("out.bin", 0);
    pcbios_print_screen();
    w(dos_far_peek(0x50, 0));
    w(marker);
    dos_close(pcbios_test_h);
    pcbios_exit(0);
    return 0;
}
EOF
run_com prtsc
set -- $(read_words out.bin) x x
{ [ "$1" = "0" ] || [ "$1" = "255" ]; } && ok=1 || ok=0
check pcbios_print_screen_completes "$ok" "expected 0050:0000 = 0 or 255, got $1"
[ "$2" = "42" ] && ok=1 || ok=0
check pcbios_print_screen_returns_to_caller "$ok" "expected marker=42, got $2"

exit $fail
