#ifndef RCC_RT_PCBIOS_H
#define RCC_RT_PCBIOS_H

// PC BIOS runtime library for rcc's `--target=8086-dos` backend (IBM 5160/PC-XT and
// compatibles): video via `INT 10h`, keyboard via `INT 16h`, and raw disk sectors via
// `INT 13h` (Ralf Brown's Interrupt List has every function number used below), called
// directly rather than through MS-DOS - `src/rt/msdos/` is the `INT 21h` counterpart, and
// the two can be linked together (they share no globals or labels).
//
// This target's backend is used instead of plain `8086`/`8088` purely for its loader
// convention: DOS gets the CPU into real mode with the BIOS resident before a `.com`
// program's entry point ever runs. rcc itself never builds a boot sector (out of scope -
// see `docs/known-bugs.md`'s `8086`/`8088` entry), so a BIOS-calling program still needs
// DOS (or an emulator that stands in for it, such as DOSBox-X) to get loaded and started at
// all; it just never calls back into DOS (`INT 21h`) once running.
//
// Every value crossing from C into an `asm { }` block goes through one of the `pcbios_rt_w*`
// globals, read back with `[g_name]`, never a local or parameter (only a global has a fixed
// address an asm block's literal text can name). Two byte-sized register halves are usually
// combined into one 16-bit staging word at the C level (`pcbios_rt_w = 3584 + c` for
// `ah=0x0E,al=c`) and results are split back out with `/ 256` (high byte) or a truncating
// `return` (low byte). The globals carry a `pcbios_` prefix, unlike `msdos.c`'s own `rt_w`
// through `rt_w5`, so a program linking both libraries never gets two conflicting
// definitions of the same global. None of these wrappers are reentrant.
//
// Every call that takes a buffer through `ES` (`INT 13h` disk transfers and format,
// `INT 10h`/`13h`'s `ES:BP` string) loads `ES` from `DS` itself around the call and restores
// it afterwards, so the library's buffers are reached correctly whatever `ES` held before.
//
// Include this file directly (`#include "pcbios.c"`) for a single-file `--format=raw`
// build, or compile pcbios.c on its own and `--link` it (`--format=coff`/`elf`).

// Sets the video mode via `INT 10h`/`00h` (3 = 80x25 16-color text, the BIOS default).
void pcbios_set_mode(unsigned char mode);
// Sets the text-mode cursor's shape via `INT 10h`/`01h` - `start`/`end` are scan lines
// within the character cell (0-based from the top; a normal underline cursor on a CGA/EGA
// 8-scan-line cell is `pcbios_set_cursor_shape(6, 7)`). Bit 5 of `start` hides the cursor
// entirely on most BIOSes (`pcbios_set_cursor_shape(32, 0)`).
void pcbios_set_cursor_shape(unsigned char start, unsigned char end);
// Writes one character via `INT 10h`/`0Eh` (teletype output: advances the cursor, scrolls
// at the bottom of the screen, and `\r`/`\n`/`\b`/BEL behave as a real terminal's).
void pcbios_putchar(unsigned char c);
// pcbios_putchar() with foreground color `color` for graphics modes (`INT 10h`/`0Eh` takes it
// in BL, and ignores it in text modes). pcbios_putchar() passes color 0, which in a graphics
// mode draws the character in the background color.
void pcbios_putchar_color(unsigned char c, unsigned char color);
// Writes a NUL-terminated string one character at a time via pcbios_putchar().
void pcbios_puts(char *s);
// Moves the cursor via `INT 10h`/`02h` (page 0). `row` is 0-24, `col` is 0-79 in the
// default 80x25 text mode.
void pcbios_set_cursor(unsigned char row, unsigned char col);
// The cursor's current row/column via `INT 10h`/`03h` (page 0).
unsigned char pcbios_cursor_row();
unsigned char pcbios_cursor_col();
// The cursor's current start/end scan lines via the same `INT 10h`/`03h` call (CH/CL) -
// the values pcbios_set_cursor_shape() last set.
unsigned char pcbios_cursor_shape_start();
unsigned char pcbios_cursor_shape_end();
// Reads the light pen via `INT 10h`/`04h` (CGA/EGA). Returns nonzero if the pen has been
// triggered, in which case the four accessors below hold the position it reported:
// character row/column, and pixel row/column (the pixel column is a word, since it can
// exceed 255 in 640-wide modes).
unsigned char pcbios_light_pen();
unsigned char pcbios_light_pen_row();
unsigned char pcbios_light_pen_col();
unsigned char pcbios_light_pen_pixel_row();
int pcbios_light_pen_pixel_col();
// Writes `c` with attribute byte `attr` at the cursor `count` times via `INT 10h`/`09h`
// (page 0) - unlike pcbios_putchar(), this does not move the cursor or interpret `c` as a
// control character. `attr`'s low nibble is the foreground color, the high nibble the
// background (bit 7 blinks instead of a bright background, on most real CGA/EGA/VGA cards).
void pcbios_write_attr(unsigned char c, unsigned char attr, unsigned char count);
// Clears the whole 80x25 screen and homes the cursor via `INT 10h`/`06h` (scroll the entire
// window up by its own height), filling with attribute byte 7 (white on black).
void pcbios_clear_screen();
// The character/attribute byte already on screen at the cursor, via `INT 10h`/`08h` (page
// 0) - reads back what pcbios_putchar()/pcbios_write_attr() actually left there, without
// disturbing it.
unsigned char pcbios_peek_char();
unsigned char pcbios_peek_attr();
// Selects display page `page` via `INT 10h`/`05h` (page 0 unless the card has extra video
// RAM for more - most of this library's own calls assume page 0, so this is only useful
// alongside a program that also writes page 1+ directly).
void pcbios_select_active_page(unsigned char page);
// Scrolls the rectangle (`top`,`left`)-(`bottom`,`right`) up/down by `lines` rows via
// `INT 10h`/`06h`/`07h`, filling the rows this exposes with attribute byte `attr`.
// `lines` = 0 blanks the whole rectangle instead of scrolling it. Unlike
// pcbios_clear_screen() (which is always the full 80x25 screen, attribute 7), these cover
// an arbitrary sub-window and attribute.
void pcbios_scroll_up(unsigned char lines, unsigned char attr, unsigned char top, unsigned char left,
                       unsigned char bottom, unsigned char right);
void pcbios_scroll_down(unsigned char lines, unsigned char attr, unsigned char top, unsigned char left,
                         unsigned char bottom, unsigned char right);
// Writes `c` at the cursor `count` times via `INT 10h`/`0Ah` (page 0) - like
// pcbios_write_attr(), doesn't move the cursor, but leaves whatever attribute byte is
// already on screen alone instead of overwriting it.
void pcbios_write_char(unsigned char c, unsigned char count);
// The current video mode/column count/active page via `INT 10h`/`0Fh`. Each is a separate
// call (this dialect has no way to stage three results from one call into three different
// return values at once).
unsigned char pcbios_get_video_mode();
unsigned char pcbios_get_video_columns();
unsigned char pcbios_get_video_page();
// Plots/reads one pixel at (`row`,`col`) via `INT 10h`/`0Ch`/`0Dh` (page 0) - only
// meaningful in a graphics mode (e.g. mode 4/5/6 on CGA); `color` is a palette index,
// masked by the mode's own bits-per-pixel. `row`/`col` are `int`, not `unsigned char`,
// since CGA's 640-wide mode 6 exceeds a byte's range.
void pcbios_write_pixel(int row, int col, unsigned char color);
unsigned char pcbios_read_pixel(int row, int col);
// Sets the CGA background color (border color in text modes) via `INT 10h`/`0Bh`, BH = 0.
// `color` is 0-15; bit 4 selects the bright foreground set in 320x200 graphics modes.
void pcbios_set_background(unsigned char color);
// Selects CGA 320x200 palette `palette` via `INT 10h`/`0Bh`, BH = 1: 0 = green/red/brown,
// 1 = cyan/magenta/white.
void pcbios_set_palette(unsigned char palette);
// Writes `len` characters of `s` at (`row`,`col`) in one `INT 10h`/`13h` call, all in
// attribute `attr`, without moving the cursor (write mode 0: BIOS reads only characters
// from `s`, not interleaved attribute bytes). `s` doesn't need to be NUL-terminated -
// exactly `len` bytes are read, so embedded NULs are written like any other character.
void pcbios_write_string(unsigned char row, unsigned char col, unsigned char attr, char *s, unsigned char len);

// Reads one key via `INT 16h`/`00h`, blocking until one is available. Returns the ASCII
// character; the scan code `INT 16h` also returns is discarded.
unsigned char pcbios_getchar();
// Reads one key via `INT 16h`/`00h`, blocking until one is available. Returns the full key
// word: scan code in the high byte, ASCII character in the low byte (0 for keys with no
// ASCII value, such as the function and cursor keys).
unsigned int pcbios_getkey();
// True (nonzero) if a key is waiting, via `INT 16h`/`01h` - doesn't block and doesn't
// consume the key.
unsigned char pcbios_haskey();
// The waiting key's word (same layout as pcbios_getkey()) via `INT 16h`/`01h`, without
// consuming it, or 0 if no key is waiting.
unsigned int pcbios_peekkey();
// Places key word `key` (scan code high, ASCII low) at the end of the BIOS keyboard buffer
// via `INT 16h`/`05h`, as if it had been typed. Returns 0 on success, 1 if the buffer is
// full.
unsigned char pcbios_store_key(unsigned int key);
// Sets the keyboard's typematic repeat via `INT 16h`/`03h`, AL = 5: `delay` is 0-3
// (250/500/750/1000 ms before repeating starts), `rate` is 0-31 (0 = 30 characters per
// second, 31 = 2).
void pcbios_set_typematic(unsigned char delay, unsigned char rate);
// Enhanced-keyboard (101/102-key) versions of pcbios_getkey()/pcbios_peekkey() via
// `INT 16h`/`10h`/`11h`: these also return the keys a standard read filters out (F11,
// F12, and the separate cursor-pad keys, whose low byte is 0xE0).
unsigned int pcbios_getkey_ext();
unsigned int pcbios_peekkey_ext();
// Enhanced-keyboard shift state via `INT 16h`/`12h`: the low byte is the same as
// pcbios_key_shift_status(); the high byte adds bit 0 = left ctrl, bit 1 = left alt,
// bit 2 = right ctrl, bit 3 = right alt, bit 4 = scroll lock down, bit 5 = num lock down,
// bit 6 = caps lock down, bit 7 = sys req down.
unsigned int pcbios_key_shift_status_ext();
// The current shift/toggle-key state via `INT 16h`/`02h`: bit 0 = right shift, bit 1 =
// left shift, bit 2 = ctrl, bit 3 = alt, bit 4 = scroll lock, bit 5 = num lock, bit 6 =
// caps lock, bit 7 = insert.
unsigned char pcbios_key_shift_status();

// The installed-equipment word via `INT 11h` (bit layout: bit 0 = at least one floppy
// drive present, bits 4-5 = initial video mode, bits 6-7 = number of floppy drives minus
// one when bit 0 is set, bit 9-11 = number of serial ports, bit 14-15 = number of
// parallel/printer ports - see Ralf Brown's Interrupt List for every other bit).
int pcbios_equipment();
// The amount of contiguous RAM below 640KB, in KB, via `INT 12h` - doesn't see any memory
// above that (extended/XMS memory needs `INT 15h`, not provided by this BIOS-only
// library - see this header's own closing comment).
int pcbios_memory_size_kb();

// Resets drive `drive`'s disk controller via `INT 13h`/`00h` (0 = first floppy, 0x80 = first
// hard disk) - needed once before the first read/write, and again after either one fails.
void pcbios_disk_reset(unsigned char drive);
// Reads one 512-byte sector (cylinder `cyl`, head `head`, sector `sector` - sectors are
// numbered from 1, not 0) from `drive` into the shared sector buffer via `INT 13h`/`02h`.
// `cyl` is 0-1023: its low 8 bits go in CH and its top 2 bits in CL bits 6-7, above the
// 6-bit sector number, so `sector` is 1-63. Returns 0 on
// success, or `INT 13h`'s own nonzero status code on failure (see Ralf Brown's Interrupt
// List for what each code means) - including status 6 ("disk changed"), which a real
// floppy controller (and at least one BIOS emulator this was verified against) can return
// on the very next operation after a write or a media insert; the documented recovery is a
// pcbios_disk_reset() followed by retrying the read once, not treating it as a hard error.
unsigned char pcbios_disk_read(unsigned char drive, int cyl, unsigned char head, unsigned char sector);
// Writes the shared sector buffer as one 512-byte sector to `drive` via `INT 13h`/`03h`. Same
// parameters and return convention as pcbios_disk_read().
unsigned char pcbios_disk_write(unsigned char drive, int cyl, unsigned char head, unsigned char sector);
// Reads/writes byte `i` (0-511) of the shared sector buffer pcbios_disk_read()/
// pcbios_disk_write() transfer through - accessors rather than a plain exported array, for
// the same reason msdos.h's dos_buf_get()/dos_buf_set() aren't either.
int pcbios_buf_get(int i);
void pcbios_buf_set(int i, unsigned char value);
// Verifies (re-reads and checks the sector's own CRC, without transferring data anywhere)
// the same (cylinder, head, sector) one sector via `INT 13h`/`04h`. Same parameters and
// return convention as pcbios_disk_read().
unsigned char pcbios_disk_verify(unsigned char drive, int cyl, unsigned char head, unsigned char sector);
// Formats track (`cyl`, `head`) of `drive` with `sectors` 512-byte sectors numbered 1 to
// `sectors` via `INT 13h`/`05h`. The track's address-field table (cylinder, head, sector,
// size code 2 for each sector) is built in the shared sector buffer, overwriting it. Uses
// the drive's current parameter table, so the media must already match the drive's
// default format. Same return convention as pcbios_disk_read().
unsigned char pcbios_disk_format_track(unsigned char drive, int cyl, unsigned char head, unsigned char sectors);
// Seeks fixed disk `drive` (0x80 and up) to cylinder `cyl` (0-1023) on head `head` via
// `INT 13h`/`0Ch`. Same return convention as pcbios_disk_read().
unsigned char pcbios_disk_seek(unsigned char drive, int cyl, unsigned char head);
// Whether fixed disk `drive` is ready, via `INT 13h`/`10h`. Returns 0 if ready, else
// `INT 13h`'s status code.
unsigned char pcbios_disk_ready(unsigned char drive);
// Recalibrates fixed disk `drive` (seeks it back to cylinder 0) via `INT 13h`/`11h`.
// Returns 0 on success, else `INT 13h`'s status code.
unsigned char pcbios_disk_recalibrate(unsigned char drive);
// The type of `drive` via `INT 13h`/`15h`: 0 = no such drive, 1 = floppy without
// change-line support, 2 = floppy with change-line support, 3 = fixed disk. For a fixed
// disk, pcbios_disk_type_sectors_high()/pcbios_disk_type_sectors_low() then hold its total
// sector count (`high * 65536 + low`).
unsigned char pcbios_disk_type(unsigned char drive);
unsigned int pcbios_disk_type_sectors_high();
unsigned int pcbios_disk_type_sectors_low();
// Whether removable media in `drive` has changed since the last access, via
// `INT 13h`/`16h` (floppy drives only - always reports "no change" on a fixed disk).
// Returns 0 (no change), 1 (change-line not supported by this drive/controller), or 6
// (media changed - the caller should pcbios_disk_reset() before touching the drive
// again).
unsigned char pcbios_disk_changed(unsigned char drive);
// The status of the last `INT 13h` operation on `drive`, via `INT 13h`/`01h` - the same
// status codes pcbios_disk_read()/pcbios_disk_write() themselves already return, provided
// separately for a caller that wants to recheck without redoing the operation.
unsigned char pcbios_disk_last_status(unsigned char drive);
// `drive`'s own geometry via `INT 13h`/`08h` - call this first; the four accessors below
// then decode its result (no asm involved in any of them - see pcbios_cursor_row()'s own
// comment for the same "one call, several decode-only accessors" shape). Returns 0 on
// success, or `INT 13h`'s own status code on failure (in which case the accessors' values
// are whatever garbage the BIOS happened to leave in CX/DX).
unsigned char pcbios_disk_get_params(unsigned char drive);
int pcbios_disk_cylinders();          // 1-1024 (the 10-bit CH+top-2-bits-of-CL field, plus one)
unsigned char pcbios_disk_heads();     // 1-255 (DH, plus one)
unsigned char pcbios_disk_sectors_per_track();  // 1-63 (CL's own low 6 bits)
unsigned char pcbios_disk_count();     // number of drives of drive's own type (floppy/fixed) BIOS knows about

// Prints the text screen on the printer via `INT 05h`. The BIOS's own result is in the byte at
// 0050:0000 afterwards (0 = done, 0xFF = error).
void pcbios_print_screen();

// Terminates the program via `INT 21h`/`4Ch` (the one DOS call this library makes - a
// `.com` process still needs it to hand control back to DOS, same as `src/rt/msdos/`'s own
// dos_exit()), with `code` as the real DOS exit code. Never returns.
void pcbios_exit(unsigned char code);

// Initializes serial port `port` (0 = COM1, 1 = COM2, ...) via `INT 14h`/`00h`. `params`
// packs baud rate (bits 5-7: 0=110,1=150,2=300,3=600,4=1200,5=2400,6=4800,7=9600), parity
// (bits 3-4: 0/2=none,1=odd,3=even), stop bits (bit 2: 0=1,1=2), and data bits (bits 0-1:
// 2=7,3=8) - see Ralf Brown's Interrupt List for the exact bit layout.
void pcbios_serial_init(unsigned char port, unsigned char params);
// Sends `c` out `port` via `INT 14h`/`01h`. Returns the line-status byte on return - bit 7
// set means the send timed out (no error otherwise; a successful send's other bits are
// the same UART status bits pcbios_serial_line_status() reports).
unsigned char pcbios_serial_send(unsigned char port, unsigned char c);
// Receives one character from `port` via `INT 14h`/`02h`, blocking until one arrives or
// the UART's own timeout elapses. Returns the character; pcbios_serial_receive_status()
// reports whether this call actually timed out instead.
unsigned char pcbios_serial_receive(unsigned char port);
// The line-status byte from the most recent pcbios_serial_receive() call - bit 7 set means
// that call timed out rather than receiving a real character.
unsigned char pcbios_serial_receive_status();
// `port`'s own UART line-status byte via `INT 14h`/`03h` (bit 0 = data ready, bit 1 =
// overrun error, bit 2 = parity error, bit 3 = framing error, bit 4 = break detected,
// bit 5 = transmit holding register empty, bit 6 = transmitter empty, bit 7 = timeout).
unsigned char pcbios_serial_line_status(unsigned char port);
// `port`'s own UART modem-status byte via the same `INT 14h`/`03h` call (bit 4 = clear to
// send, bit 5 = data set ready, bit 6 = ring indicator, bit 7 = carrier detect).
unsigned char pcbios_serial_modem_status(unsigned char port);

// Sends `c` to printer port `port` (0 = LPT1, ...) via `INT 17h`/`00h`. Returns the
// printer-status byte (same bit layout as pcbios_printer_status()) - bit 0 set anywhere
// in it means the print timed out or otherwise failed.
unsigned char pcbios_printer_putchar(unsigned char port, unsigned char c);
// Initializes (resets) printer port `port` via `INT 17h`/`01h`. Returns the same
// printer-status byte pcbios_printer_status() does.
unsigned char pcbios_printer_init(unsigned char port);
// `port`'s own status byte via `INT 17h`/`02h` (bit 0 = timeout, bit 3 = I/O error,
// bit 4 = selected, bit 5 = out of paper, bit 6 = acknowledge, bit 7 = not busy).
unsigned char pcbios_printer_status(unsigned char port);

// The system tick counter (18.2 ticks/second since midnight) via `INT 1Ah`/`00h` - call
// this first; the three accessors below then decode its result (same "one call, several
// decode-only accessors" shape as pcbios_disk_get_params()). The two ticks_* halves
// combine as `ticks_high * 65536 + ticks_low` for the full 32-bit count.
void pcbios_get_system_time();
unsigned char pcbios_time_midnight_flag();  // nonzero if midnight has passed since this was last read/cleared
int pcbios_time_ticks_high();
int pcbios_time_ticks_low();
// Sets the tick counter and clears the midnight flag via `INT 1Ah`/`01h`.
void pcbios_set_system_time(int ticks_high, int ticks_low);
// The motherboard RTC's own time-of-day via `INT 1Ah`/`02h` - call this first; the four
// accessors below decode its result. Each field is packed BCD (`0x59`, not `59`), the
// RTC's own native format - see pcbios_disk_get_params()'s comment for the same call/
// accessor shape. Returns 0 on success, 1 if the RTC isn't running (its battery is dead,
// on real hardware).
unsigned char pcbios_get_rtc_time();
unsigned char pcbios_rtc_hour_bcd();
unsigned char pcbios_rtc_minute_bcd();
unsigned char pcbios_rtc_second_bcd();
unsigned char pcbios_rtc_dst_flag();  // nonzero if daylight saving time is in effect
// Sets the RTC's time-of-day via `INT 1Ah`/`03h`. Every argument is packed BCD, same
// convention as pcbios_get_rtc_time()'s own accessors.
void pcbios_set_rtc_time(unsigned char hour_bcd, unsigned char minute_bcd, unsigned char second_bcd,
                          unsigned char dst_flag);
// The motherboard RTC's own date via `INT 1Ah`/`04h` - same call/accessor shape and packed
// BCD convention as pcbios_get_rtc_time(). `century_bcd`/`year_bcd` combine as a 4-digit
// year (`0x19`,`0x99` = 1999).
unsigned char pcbios_get_rtc_date();
unsigned char pcbios_rtc_century_bcd();
unsigned char pcbios_rtc_year_bcd();
unsigned char pcbios_rtc_month_bcd();
unsigned char pcbios_rtc_day_bcd();
// Sets the RTC's date via `INT 1Ah`/`05h`. Every argument is packed BCD.
void pcbios_set_rtc_date(unsigned char century_bcd, unsigned char year_bcd, unsigned char month_bcd,
                          unsigned char day_bcd);

// Deliberately not provided:
// - `INT 10h`/`10h`-`12h` (EGA/VGA palette, character generator, alternate select) and
//   `1Ah` (VGA display combination) - CGA/MDA-era PC/XT hardware (this library's own
//   scope) has none of this; a real EGA/VGA card still boots in CGA-compatible modes
//   these calls don't touch.
// - `INT 15h` - the original PC/XT BIOS's own functions here are the cassette-motor
//   interface (obsolete even by the XT's day - few XTs shipped with the cassette port
//   wired up) and a handful of AT-and-later services (extended memory size, device busy/
//   wait, PS/2 mouse) that need hardware this library isn't scoped to.
// - `INT 10h`/`1Bh`/`1Ch` (VGA state information and save/restore) and `4Fh` (VESA BIOS
//   extensions) - VGA/SVGA-only, outside the CGA/MDA scope above.
// - `INT 13h`/`41h`-`48h` (Enhanced Disk Drive LBA extensions) - a 1990s large-disk
//   extension that PC/XT and AT BIOSes don't have; this library addresses disks by CHS.
// - `INT 13h`/`09h` (initialize drive-pair characteristics, which needs a parameter table
//   installed in the `INT 41h`/`46h` vectors), `0Ah`/`0Bh` (read/write long, whose ECC byte
//   count is controller-specific), `0Dh` (alternate reset), `12h`-`14h` (XT
//   controller-specific diagnostics), and `17h`/`18h` (AT set-media-type for format; `18h`
//   returns a parameter table the caller would have to install in the `INT 1Eh` vector).
// - `INT 1Ah`/`06h`/`07h` (RTC alarm) - the alarm fires `INT 4Ah`, and an rcc function
//   can't be an interrupt handler (it returns with `ret`, not `iret`). The same rules out
//   anything that would hook `INT 09h` (keyboard hardware interrupt), `INT 08h`/`1Ch`
//   (timer tick), or `INT 4Ah`.
// - `INT 18h` (ROM BASIC) and `INT 19h` (bootstrap loader): both restart the machine rather
//   than return.
// - `INT 10h`/`13h`'s write modes 1-3 (interleaved character+attribute pairs, or cursor
//   repositioned after writing) - pcbios_write_string() only implements mode 0; call
//   pcbios_set_cursor() yourself afterward if the cursor needs to move.

#endif
