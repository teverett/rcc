#ifndef RCC_RT_VIC20_H
#define RCC_RT_VIC20_H

// Commodore VIC-20 runtime library for rcc's 6502 backend (--target=6502), built on the KERNAL
// jump table at $FF8A-$FFF5 (VIC-20 Programmer's Reference Guide; Lee Davison's
// commented VIC-20 ROM disassembly), on the 6560/6561 VIC chip's registers at $9000-$900F and on
// the two 6522 VIAs at $9110 and $9120. The C64 shares this KERNAL API (src/rt/c64/), but the
// VIC-20's jump table has no CINT, IOINIT or RAMTAS entry: $FF72-$FF89 holds the IRQ entry code
// instead, so those three are only reachable at their internal ROM addresses and are not wrapped.
//
// KERNAL calls take and return values in A, X, Y and the carry flag. Every value passed between C
// and an `asm { }` block goes through a global, since only a global has a fixed address an asm
// block can name: arguments are loaded with absolute `lda`/`ldx`/`ldy`, and results stored back
// with `sta`/`stx`/`sty`. Each wrapper below makes its call directly; v20_kernal() does the same
// for any entry point. None of these functions are reentrant (they share the staging globals).
//
// The library is several objects, so a program links only what it uses (the linker keeps every
// byte of every object it is given, and an unexpanded VIC-20 has only 3583 bytes, $1001-$1DFF,
// for the whole program). Each section below names its object. Every object stands alone except
// vic20_con.lib, which calls v20_chrout() from vic20.lib.
//   vic20.lib       character output, keyboard polling, STOP key
//   vic20_con.lib   colors and reverse text, line input, cursor, screen size, READST
//   vic20_kernal.lib  v20_kernal(): any KERNAL entry point with A/X/Y/carry in and out
//   vic20_sys.lib   jiffy clock, memory bounds, KERNAL messages, vectors
//   vic20_file.lib  logical files: SETLFS/SETNAM/OPEN/CLOSE/CHKIN/CHKOUT/CLRCHN/CLALL/LOAD/SAVE
//   vic20_iec.lib   the low-level serial bus calls (LISTEN, TALK, ACPTR, CIOUT, ...)
//   vic20_vic.lib   the VIC chip: colors, screen and color memory, sound, raster, light pen
//   vic20_io.lib    joystick and paddles (VIC paddle registers and VIA 1/VIA 2 lines)
// For a single-file `--format=raw` build, `#include` the .c files a program needs instead.
// Programs load and run at $1001 (`--base=$1001`) on an unexpanded machine, whose RAM is
// $0000-$03FF and $1000-$1FFF with the screen at $1E00; with 8K or more of expansion BASIC starts
// at $1201 and the screen moves to $1000.
//
// rcc's 6502 frame storage starts at $0200, on the KERNAL's page-2 and page-3 work area, and
// grows into $0400-$0FFF, which has no RAM on an unexpanded machine - see docs/known-bugs.md.

// --- vic20_kernal.lib: generic KERNAL call ------------------------------------------------------

// Calls the KERNAL entry point `addr` with A, X, Y and the carry flag (`carry` nonzero sets it)
// and returns A on exit; v20_kernal_x(), v20_kernal_y() and v20_kernal_carry() return X, Y and
// the carry flag of the same call.
unsigned char v20_kernal(unsigned int addr, unsigned char a, unsigned char x, unsigned char y,
                         unsigned char carry);
unsigned char v20_kernal_x();
unsigned char v20_kernal_y();
unsigned char v20_kernal_carry();

// KERNAL jump table.
#define V20_RESTOR 0xFF8Au
#define V20_VECTOR 0xFF8Du
#define V20_SETMSG 0xFF90u
#define V20_SECOND 0xFF93u
#define V20_TKSA 0xFF96u
#define V20_MEMTOP 0xFF99u
#define V20_MEMBOT 0xFF9Cu
#define V20_SCNKEY 0xFF9Fu
#define V20_SETTMO 0xFFA2u
#define V20_ACPTR 0xFFA5u
#define V20_CIOUT 0xFFA8u
#define V20_UNTLK 0xFFABu
#define V20_UNLSN 0xFFAEu
#define V20_LISTEN 0xFFB1u
#define V20_TALK 0xFFB4u
#define V20_READST 0xFFB7u
#define V20_SETLFS 0xFFBAu
#define V20_SETNAM 0xFFBDu
#define V20_OPEN 0xFFC0u
#define V20_CLOSE 0xFFC3u
#define V20_CHKIN 0xFFC6u
#define V20_CHKOUT 0xFFC9u
#define V20_CLRCHN 0xFFCCu
#define V20_CHRIN 0xFFCFu
#define V20_CHROUT 0xFFD2u
#define V20_LOAD 0xFFD5u
#define V20_SAVE 0xFFD8u
#define V20_SETTIM 0xFFDBu
#define V20_RDTIM 0xFFDEu
#define V20_STOP 0xFFE1u
#define V20_GETIN 0xFFE4u
#define V20_CLALL 0xFFE7u
#define V20_UDTIM 0xFFEAu
#define V20_SCREEN 0xFFEDu
#define V20_PLOT 0xFFF0u
#define V20_IOBASE 0xFFF3u

// --- vic20.lib: console ---------------------------------------------------------------------------

// Writes one PETSCII character to the current output channel (the screen unless v20_chkout()
// redirected it) via CHROUT.
void v20_chrout(unsigned char c);
void v20_puts(char *s);
void v20_crout();                                    // CHROUT 13
void v20_clrscr();                                   // CHROUT 147: clear screen, cursor home
// Returns the next character from the keyboard buffer via GETIN, or 0 if it is empty.
unsigned char v20_getin();
// Blocks until a key is available and returns it, by polling v20_getin().
unsigned char v20_getch();
// Nonzero while RUN/STOP is down (STOP, which also clears the keyboard buffer when it is).
unsigned char v20_checkstop();

// --- vic20_con.lib: more console ----------------------------------------------------------------

void v20_home();                                     // CHROUT 19: cursor home
// The color (V20_BLACK..V20_YELLOW) CHROUT gives new characters, via its PETSCII control code.
void v20_textcolor(unsigned char color);
// Reverse video on (CHROUT 18) or off (CHROUT 146) for the characters that follow.
void v20_reverse(unsigned char on);
// Reads one character from the current input channel via CHRIN. From the keyboard this runs the
// screen editor until RETURN and then returns the line one character per call, ending with 13.
unsigned char v20_chrin();
// Reads a line with v20_chrin() into `buf` (`max` + 1 bytes: at most `max` characters, then a NUL;
// the 13 is dropped) and returns its length. A file's line also ends at end of file.
int v20_readline(char *buf, int max);
// Moves the text cursor to column `col` (0-21), row `row` (0-22), via PLOT with carry clear.
void v20_gotoxy(unsigned char col, unsigned char row);
// The cursor's column and row, via PLOT with carry set.
unsigned char v20_wherex();
unsigned char v20_wherey();
// Screen columns (22) and rows (23), via SCREEN.
unsigned char v20_screen_cols();
unsigned char v20_screen_rows();
// The KERNAL I/O status byte ST, via READST.
unsigned char v20_readst();

// ST bits (PRG, READST).
#define V20_ST_TIMEOUT_WRITE 0x01
#define V20_ST_TIMEOUT_READ 0x02
#define V20_ST_SHORT_BLOCK 0x04
#define V20_ST_LONG_BLOCK 0x08
#define V20_ST_VERIFY_ERROR 0x10
#define V20_ST_CHECKSUM 0x20
#define V20_ST_EOF 0x40
#define V20_ST_DEVICE_NOT_PRESENT 0x80

// VIC color numbers. Character, border and v20_textcolor() colors are 0-7; the background and
// auxiliary colors are 0-15.
#define V20_BLACK 0
#define V20_WHITE 1
#define V20_RED 2
#define V20_CYAN 3
#define V20_PURPLE 4
#define V20_GREEN 5
#define V20_BLUE 6
#define V20_YELLOW 7
#define V20_ORANGE 8
#define V20_LIGHT_ORANGE 9
#define V20_PINK 10
#define V20_LIGHT_CYAN 11
#define V20_LIGHT_PURPLE 12
#define V20_LIGHT_GREEN 13
#define V20_LIGHT_BLUE 14
#define V20_LIGHT_YELLOW 15

// --- vic20_sys.lib: clock, memory, messages, vectors --------------------------------------------

// The jiffy clock ($A0-$A2, 1/60 s since power-on or the last set) via RDTIM/SETTIM.
unsigned long v20_rdtim();
void v20_settim(unsigned long jiffies);
// Advances the jiffy clock by one tick and checks the STOP key (UDTIM, normally called by the IRQ).
void v20_udtim();
// Scans the keyboard into the keyboard buffer (SCNKEY, normally called by the IRQ).
void v20_scnkey();
// Top and bottom of the RAM the KERNAL hands to BASIC, via MEMTOP/MEMBOT ($1E00 and $1000 on an
// unexpanded machine).
unsigned int v20_memtop();
void v20_set_memtop(unsigned int addr);
unsigned int v20_membot();
void v20_set_membot(unsigned int addr);
// Base address of the I/O devices ($9110, VIA 1), via IOBASE.
unsigned int v20_iobase();
// Which KERNAL messages are printed (SETMSG): bit 7 error messages, bit 6 control messages.
void v20_setmsg(unsigned char flags);
// IEEE-488 cartridge timeout flag (SETTMO): bit 7 set disables timeouts.
void v20_settmo(unsigned char flags);
// Copies the 32 bytes of RAM vectors at $0314-$0333 to `table` (VECTOR with carry set) or sets
// them from `table` (carry clear).
void v20_vector_read(unsigned char *table);
void v20_vector_write(unsigned char *table);
// Restores the default RAM vectors (RESTOR).
void v20_restor();

// --- vic20_file.lib: logical files --------------------------------------------------------------

// Sets the logical file number, device and secondary address for the next OPEN/LOAD/SAVE (SETLFS).
void v20_setlfs(unsigned char lfn, unsigned char device, unsigned char secondary);
// Sets the file name for the next OPEN/LOAD/SAVE (SETNAM); `name` must stay valid until then.
void v20_setnam(char *name);
// SETLFS, SETNAM and OPEN; returns 0 or a KERNAL error number (below).
unsigned char v20_open(unsigned char lfn, unsigned char device, unsigned char secondary, char *name);
// OPEN with the parameters already set by SETLFS/SETNAM; returns 0 or a KERNAL error number.
unsigned char v20_open_file();
void v20_close(unsigned char lfn);
// Makes `lfn` the input (CHKIN) or output (CHKOUT) channel; returns 0 or a KERNAL error number.
unsigned char v20_chkin(unsigned char lfn);
unsigned char v20_chkout(unsigned char lfn);
// Restores the keyboard and screen as the input and output channels (CLRCHN).
void v20_clrchn();
// Closes every file and restores the default channels (CLALL).
void v20_clall();
// Loads file `name` from `device`: at the address in its first two bytes (v20_load), or at `addr`
// (v20_load_at). v20_verify() compares instead of loading (a mismatch sets
// V20_ST_VERIFY_ERROR in v20_readst()). Each returns 0 or a KERNAL error number, and
// v20_load_end() is then the address after the last byte loaded.
unsigned char v20_load(char *name, unsigned char device);
unsigned char v20_load_at(char *name, unsigned char device, unsigned int addr);
unsigned char v20_verify(char *name, unsigned char device);
unsigned int v20_load_end();
// Saves `start` up to but not including `end` as file `name` on `device` (SAVE, through the zero
// page pointer at $FB/$FC); returns 0 or a KERNAL error number.
unsigned char v20_save(char *name, unsigned char device, unsigned int start, unsigned int end);

// KERNAL error numbers (PRG, "Error codes").
#define V20_ERR_STOP 0
#define V20_ERR_TOO_MANY_FILES 1
#define V20_ERR_FILE_OPEN 2
#define V20_ERR_FILE_NOT_OPEN 3
#define V20_ERR_FILE_NOT_FOUND 4
#define V20_ERR_DEVICE_NOT_PRESENT 5
#define V20_ERR_NOT_INPUT_FILE 6
#define V20_ERR_NOT_OUTPUT_FILE 7
#define V20_ERR_MISSING_FILE_NAME 8
#define V20_ERR_ILLEGAL_DEVICE 9

// --- vic20_iec.lib: serial bus ------------------------------------------------------------------

void v20_listen(unsigned char device);               // LISTEN
void v20_second(unsigned char secondary);            // SECOND: secondary address after LISTEN
void v20_ciout(unsigned char c);                     // CIOUT: one byte to the listener
void v20_unlsn();                                    // UNLSN
void v20_talk(unsigned char device);                 // TALK
void v20_tksa(unsigned char secondary);              // TKSA: secondary address after TALK
unsigned char v20_acptr();                           // ACPTR: one byte from the talker
void v20_untlk();                                    // UNTLK

// --- vic20_vic.lib: VIC chip --------------------------------------------------------------------

// Reads/writes VIC register `reg` ($9000+reg, 0-15).
unsigned char v20_vic_read(unsigned char reg);
void v20_vic_write(unsigned char reg, unsigned char value);
// Border color (0-7, $900F bits 0-2) and background color (0-15, $900F bits 4-7).
void v20_border(unsigned char color);
void v20_background(unsigned char color);
unsigned char v20_border_color();
unsigned char v20_background_color();
// Auxiliary color for multicolor characters (0-15, $900E bits 4-7).
void v20_aux_color(unsigned char color);
// Nonzero shows every character cell in reverse ($900F bit 3 clear).
void v20_inverse_mode(unsigned char on);
// Screen code and color of the character cell at column `col`, row `row` of the 22-column
// screen, written directly to screen memory (the page in HIBASE, $0288) and color RAM ($9400, or
// $9600 when $9002 bit 7 is set, as it is with the screen at $1E00).
void v20_poke_char(unsigned char col, unsigned char row, unsigned char code, unsigned char color);
unsigned char v20_peek_char(unsigned char col, unsigned char row);
unsigned char v20_peek_color(unsigned char col, unsigned char row);
// Master volume (0-15, $900E bits 0-3).
void v20_volume(unsigned char volume);
// Voice `voice` (0-2 the three tone oscillators, lowest to highest octave, 3 the noise generator;
// $900A-$900D): v20_sound() turns it on (bit 7) at frequency value `freq` (0-127, bits 0-6) and
// v20_sound_stop() turns it off.
void v20_sound(unsigned char voice, unsigned char freq);
void v20_sound_stop(unsigned char voice);
// Turns all four voices off and sets the volume to 0.
void v20_sound_off();
// Current raster line (9 bits: $9004 holds bits 8-1, $9003 bit 7 holds bit 0).
unsigned int v20_raster();
// Busy-waits until the raster reaches line `line`.
void v20_wait_raster(unsigned int line);
// Light pen position latched by the VIC ($9006, $9007).
unsigned char v20_lightpen_x();
unsigned char v20_lightpen_y();

// --- vic20_io.lib: joystick and paddles ---------------------------------------------------------

// Joystick state, active-high: the V20_JOY_* bits below. Up, down, left and fire are VIA 1 port A
// bits 2-5 ($911F); right is VIA 2 port B bit 7 ($9120), which the keyboard scan drives as an
// output, so it is switched to an input with interrupts off for the read and then restored.
// Interrupts are enabled on return.
unsigned char v20_joystick();
// Paddle `paddle` (0 = X at $9008, 1 = Y at $9009).
unsigned char v20_paddle(unsigned char paddle);
// Nonzero while paddle `paddle`'s fire button is down (X: the joystick-left line, Y: the
// joystick-right line). Interrupts are enabled on return.
unsigned char v20_paddle_fire(unsigned char paddle);

#define V20_JOY_UP 0x01
#define V20_JOY_DOWN 0x02
#define V20_JOY_LEFT 0x04
#define V20_JOY_RIGHT 0x08
#define V20_JOY_FIRE 0x10

#endif
