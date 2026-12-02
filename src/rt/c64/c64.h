#ifndef RCC_RT_C64_H
#define RCC_RT_C64_H

// Commodore 64 runtime library for rcc's 6502 backend (--target=6502), built on the KERNAL jump
// table documented in the Commodore 64 Programmer's Reference Guide (PRG) and on the SID, VIC-II
// and CIA registers memory-mapped at $D000-$DFFF. The VIC-20 has the same KERNAL jump table, but
// src/rt/vic20/ is a separate library: each machine gets its own runtime directory.
//
// KERNAL calls take and return values in A, X, Y and the carry flag. Every value passed between C
// and an `asm { }` block goes through a global, since only a global has a fixed address an asm
// block can name: arguments are loaded with absolute `lda`/`ldx`/`ldy`, and results stored back
// with `sta`/`stx`/`sty`. c64_kernal() does this for any entry point; the wrappers below are built
// on it. None of these functions are reentrant (they share the staging globals).
//
// The library is seven objects, so a program links only what it uses (the linker keeps every byte
// of every object it is given). Each section below names its object; every object needs c64.lib.
//   c64.lib       c64_kernal(), console output and input, cursor, screen size, READST
//   c64_sys.lib   jiffy clock, memory bounds, KERNAL messages, vectors, system init calls
//   c64_file.lib  logical files: SETLFS/SETNAM/OPEN/CLOSE/CHKIN/CHKOUT/CLRCHN/CLALL/LOAD/SAVE
//   c64_iec.lib   the low-level serial bus calls (LISTEN, TALK, ACPTR, CIOUT, ...)
//   c64_sid.lib   the SID sound chip
//   c64_vic.lib   the VIC-II: colors, screen and color memory, sprites, raster, display modes
//   c64_cia.lib   joysticks, paddles and the CIA time-of-day clock
// For a single-file `--format=raw` build, `#include` the .c files a program needs instead.
// Programs load and run at $0801 (`--base=2049`).
//
// RAMTAS ($FF87) is not wrapped: it clears zero page and pages 2-3, which hold rcc's
// pseudo-registers and frame storage, so it would destroy the calling program's state.
//
// rcc's 6502 zero-page pseudo-registers start at $0000, on the 6510's I/O port, and its frame
// storage at $0200, on the KERNAL's work area - see docs/known-bugs.md.

// --- c64.lib: generic KERNAL call --------------------------------------------------------------

// Calls the KERNAL entry point `addr` with A, X, Y and the carry flag (`carry` nonzero sets it)
// and returns A on exit; c64_kernal_x(), c64_kernal_y() and c64_kernal_carry() return X, Y and
// the carry flag of the same call.
unsigned char c64_kernal(unsigned int addr, unsigned char a, unsigned char x, unsigned char y,
                         unsigned char carry);
unsigned char c64_kernal_x();
unsigned char c64_kernal_y();
unsigned char c64_kernal_carry();

// KERNAL jump table.
#define C64_CINT 0xFF81u
#define C64_IOINIT 0xFF84u
#define C64_RAMTAS 0xFF87u
#define C64_RESTOR 0xFF8Au
#define C64_VECTOR 0xFF8Du
#define C64_SETMSG 0xFF90u
#define C64_SECOND 0xFF93u
#define C64_TKSA 0xFF96u
#define C64_MEMTOP 0xFF99u
#define C64_MEMBOT 0xFF9Cu
#define C64_SCNKEY 0xFF9Fu
#define C64_SETTMO 0xFFA2u
#define C64_ACPTR 0xFFA5u
#define C64_CIOUT 0xFFA8u
#define C64_UNTLK 0xFFABu
#define C64_UNLSN 0xFFAEu
#define C64_LISTEN 0xFFB1u
#define C64_TALK 0xFFB4u
#define C64_READST 0xFFB7u
#define C64_SETLFS 0xFFBAu
#define C64_SETNAM 0xFFBDu
#define C64_OPEN 0xFFC0u
#define C64_CLOSE 0xFFC3u
#define C64_CHKIN 0xFFC6u
#define C64_CHKOUT 0xFFC9u
#define C64_CLRCHN 0xFFCCu
#define C64_CHRIN 0xFFCFu
#define C64_CHROUT 0xFFD2u
#define C64_LOAD 0xFFD5u
#define C64_SAVE 0xFFD8u
#define C64_SETTIM 0xFFDBu
#define C64_RDTIM 0xFFDEu
#define C64_STOP 0xFFE1u
#define C64_GETIN 0xFFE4u
#define C64_CLALL 0xFFE7u
#define C64_UDTIM 0xFFEAu
#define C64_SCREEN 0xFFEDu
#define C64_PLOT 0xFFF0u
#define C64_IOBASE 0xFFF3u

// --- c64.lib: console ---------------------------------------------------------------------------

// Writes one PETSCII character to the current output channel (the screen unless c64_chkout()
// redirected it) via CHROUT.
void c64_chrout(unsigned char c);
void c64_puts(char *s);
void c64_crout();                                    // CHROUT 13
void c64_clrscr();                                   // CHROUT 147: clear screen, cursor home
void c64_home();                                     // CHROUT 19: cursor home
void c64_textcolor(unsigned char color);             // the color CHROUT gives new characters
// Returns the next character from the keyboard buffer via GETIN, or 0 if it is empty.
unsigned char c64_getin();
// Blocks until a key is available and returns it, by polling c64_getin().
unsigned char c64_getch();
// Nonzero while RUN/STOP is down (STOP, which also clears the keyboard buffer when it is).
unsigned char c64_checkstop();
// Reads one character from the current input channel via CHRIN. From the keyboard this runs the
// screen editor until RETURN and then returns the line one character per call, ending with 13.
unsigned char c64_chrin();
// Reads a line with c64_chrin() into `buf` (`max` + 1 bytes: at most `max` characters, then a NUL;
// the 13 is dropped) and returns its length. A file's line also ends at end of file.
int c64_readline(char *buf, int max);
// Moves the text cursor to column `col` (0-39), row `row` (0-24), via PLOT with carry clear.
void c64_gotoxy(unsigned char col, unsigned char row);
// The cursor's column and row, via PLOT with carry set.
unsigned char c64_wherex();
unsigned char c64_wherey();
// Screen columns (40) and rows (25), via SCREEN.
unsigned char c64_screen_cols();
unsigned char c64_screen_rows();
// The KERNAL I/O status byte ST, via READST.
unsigned char c64_readst();

// ST bits (PRG, READST).
#define C64_ST_TIMEOUT_WRITE 0x01
#define C64_ST_TIMEOUT_READ 0x02
#define C64_ST_SHORT_BLOCK 0x04
#define C64_ST_LONG_BLOCK 0x08
#define C64_ST_VERIFY_ERROR 0x10
#define C64_ST_CHECKSUM 0x20
#define C64_ST_EOF 0x40
#define C64_ST_DEVICE_NOT_PRESENT 0x80

// PETSCII colors (CHR$ codes) for c64_textcolor(), and VIC-II color numbers for c64_vic.lib.
#define C64_BLACK 0
#define C64_WHITE 1
#define C64_RED 2
#define C64_CYAN 3
#define C64_PURPLE 4
#define C64_GREEN 5
#define C64_BLUE 6
#define C64_YELLOW 7
#define C64_ORANGE 8
#define C64_BROWN 9
#define C64_LIGHT_RED 10
#define C64_DARK_GREY 11
#define C64_GREY 12
#define C64_LIGHT_GREEN 13
#define C64_LIGHT_BLUE 14
#define C64_LIGHT_GREY 15

// --- c64_sys.lib: clock, memory, messages, vectors, init ----------------------------------------

// The jiffy clock ($A0-$A2, 1/60 s since power-on or the last set) via RDTIM/SETTIM.
unsigned long c64_rdtim();
void c64_settim(unsigned long jiffies);
// Advances the jiffy clock by one tick and checks the STOP key (UDTIM, normally called by the IRQ).
void c64_udtim();
// Scans the keyboard into the keyboard buffer (SCNKEY, normally called by the IRQ).
void c64_scnkey();
// Top and bottom of the RAM the KERNAL hands to BASIC, via MEMTOP/MEMBOT.
unsigned int c64_memtop();
void c64_set_memtop(unsigned int addr);
unsigned int c64_membot();
void c64_set_membot(unsigned int addr);
// Base address of the I/O devices ($DC00, CIA 1), via IOBASE.
unsigned int c64_iobase();
// Which KERNAL messages are printed (SETMSG): bit 7 error messages, bit 6 control messages.
void c64_setmsg(unsigned char flags);
// IEEE-488 cartridge timeout flag (SETTMO): bit 7 set disables timeouts.
void c64_settmo(unsigned char flags);
// Copies the 32 bytes of RAM vectors at $0314-$0333 to `table` (VECTOR with carry set) or sets
// them from `table` (carry clear).
void c64_vector_read(unsigned char *table);
void c64_vector_write(unsigned char *table);
// Restores the default RAM vectors (RESTOR).
void c64_restor();
// Initializes the VIC-II and screen editor (CINT): clears the screen and resets the cursor.
void c64_cint();
// Initializes the CIAs, SID volume and the 6510 port (IOINIT).
void c64_ioinit();

// --- c64_file.lib: logical files ----------------------------------------------------------------

// Sets the logical file number, device and secondary address for the next OPEN/LOAD/SAVE (SETLFS).
void c64_setlfs(unsigned char lfn, unsigned char device, unsigned char secondary);
// Sets the file name for the next OPEN/LOAD/SAVE (SETNAM); `name` must stay valid until then.
void c64_setnam(char *name);
// SETLFS, SETNAM and OPEN; returns 0 or a KERNAL error number (below).
unsigned char c64_open(unsigned char lfn, unsigned char device, unsigned char secondary, char *name);
// OPEN with the parameters already set by SETLFS/SETNAM; returns 0 or a KERNAL error number.
unsigned char c64_open_file();
void c64_close(unsigned char lfn);
// Makes `lfn` the input (CHKIN) or output (CHKOUT) channel; returns 0 or a KERNAL error number.
unsigned char c64_chkin(unsigned char lfn);
unsigned char c64_chkout(unsigned char lfn);
// Restores the keyboard and screen as the input and output channels (CLRCHN).
void c64_clrchn();
// Closes every file and restores the default channels (CLALL).
void c64_clall();
// Loads file `name` from `device`: at the address in its first two bytes (c64_load), or at `addr`
// (c64_load_at). c64_verify() compares instead of loading (a mismatch sets
// C64_ST_VERIFY_ERROR in c64_readst()). Each returns 0 or a KERNAL error number, and
// c64_load_end() is then the address after the last byte loaded.
unsigned char c64_load(char *name, unsigned char device);
unsigned char c64_load_at(char *name, unsigned char device, unsigned int addr);
unsigned char c64_verify(char *name, unsigned char device);
unsigned int c64_load_end();
// Saves `start` up to but not including `end` as file `name` on `device` (SAVE, through the zero
// page pointer at $FB/$FC); returns 0 or a KERNAL error number.
unsigned char c64_save(char *name, unsigned char device, unsigned int start, unsigned int end);

// KERNAL error numbers (PRG, "Error codes").
#define C64_ERR_STOP 0
#define C64_ERR_TOO_MANY_FILES 1
#define C64_ERR_FILE_OPEN 2
#define C64_ERR_FILE_NOT_OPEN 3
#define C64_ERR_FILE_NOT_FOUND 4
#define C64_ERR_DEVICE_NOT_PRESENT 5
#define C64_ERR_NOT_INPUT_FILE 6
#define C64_ERR_NOT_OUTPUT_FILE 7
#define C64_ERR_MISSING_FILE_NAME 8
#define C64_ERR_ILLEGAL_DEVICE 9

// --- c64_iec.lib: serial bus ----------------------------------------------------------------------

void c64_listen(unsigned char device);               // LISTEN
void c64_second(unsigned char secondary);            // SECOND: secondary address after LISTEN
void c64_ciout(unsigned char c);                     // CIOUT: one byte to the listener
void c64_unlsn();                                    // UNLSN
void c64_talk(unsigned char device);                 // TALK
void c64_tksa(unsigned char secondary);              // TKSA: secondary address after TALK
unsigned char c64_acptr();                           // ACPTR: one byte from the talker
void c64_untlk();                                    // UNTLK

// --- c64_sid.lib: SID ---------------------------------------------------------------------------

// Writes SID register `reg` (0-24, $D400+reg). Registers 0-24 are write-only.
void c64_sid_write(unsigned char reg, unsigned char value);
// Voice `voice` (0-2): 16-bit frequency, 12-bit pulse width, control register (waveform | gate
// bits below), attack/decay/sustain/release (each 0-15).
void c64_sid_freq(unsigned char voice, unsigned int freq);
void c64_sid_pulse(unsigned char voice, unsigned int width);
void c64_sid_control(unsigned char voice, unsigned char control);
void c64_sid_adsr(unsigned char voice, unsigned char attack, unsigned char decay,
                  unsigned char sustain, unsigned char release);
// 11-bit filter cutoff, resonance (0-15) and the voices routed through the filter (bits 0-2,
// bit 3 the external input).
void c64_sid_filter(unsigned int cutoff, unsigned char resonance, unsigned char route);
// Filter mode (C64_SID_LOWPASS etc., plus C64_SID_VOICE3_OFF) and master volume (0-15).
void c64_sid_volume(unsigned char mode, unsigned char volume);
// Writes 0 to all 25 write-only registers, silencing every voice.
void c64_sid_reset();
// The readable registers: paddle X/Y, voice 3's oscillator output and envelope.
unsigned char c64_sid_potx();
unsigned char c64_sid_poty();
unsigned char c64_sid_osc3();
unsigned char c64_sid_env3();

#define C64_SID_GATE 0x01
#define C64_SID_SYNC 0x02
#define C64_SID_RING 0x04
#define C64_SID_TEST 0x08
#define C64_SID_TRIANGLE 0x10
#define C64_SID_SAWTOOTH 0x20
#define C64_SID_PULSE 0x40
#define C64_SID_NOISE 0x80
#define C64_SID_LOWPASS 0x10
#define C64_SID_BANDPASS 0x20
#define C64_SID_HIGHPASS 0x40
#define C64_SID_VOICE3_OFF 0x80

// --- c64_vic.lib: VIC-II ------------------------------------------------------------------------

// Reads/writes VIC-II register `reg` ($D000+reg, 0-46).
unsigned char c64_vic_read(unsigned char reg);
void c64_vic_write(unsigned char reg, unsigned char value);
void c64_border(unsigned char color);                // $D020
void c64_background(unsigned char color);            // $D021
// Background colors 0-3 ($D021-$D024; 1-3 are used by multicolor and extended color modes).
void c64_background_n(unsigned char n, unsigned char color);
unsigned char c64_border_color();
unsigned char c64_background_color();
// Screen code and color of the character cell at column `col`, row `row`, written directly to
// screen memory (the page in HIBASE, $0288) and color RAM ($D800).
void c64_poke_char(unsigned char col, unsigned char row, unsigned char code, unsigned char color);
unsigned char c64_peek_char(unsigned char col, unsigned char row);
unsigned char c64_peek_color(unsigned char col, unsigned char row);
// Current raster line (0-311 PAL, 0-262 NTSC), from $D012 and bit 7 of $D011.
unsigned int c64_raster();
// Busy-waits until the raster reaches line `line`.
void c64_wait_raster(unsigned int line);
// Sprite `n` (0-7): position (x 0-511), enable, color, data block (the sprite pointer at screen
// memory + $3F8 + n, block * 64 within the VIC bank), expansion, multicolor and priority.
void c64_sprite_pos(unsigned char n, unsigned int x, unsigned char y);
void c64_sprite_enable(unsigned char n, unsigned char on);
void c64_sprite_color(unsigned char n, unsigned char color);
void c64_sprite_pointer(unsigned char n, unsigned char block);
void c64_sprite_expand(unsigned char n, unsigned char wide, unsigned char tall);
void c64_sprite_multicolor(unsigned char n, unsigned char on);
// The two colors shared by multicolor sprites ($D025, $D026).
void c64_sprite_multicolors(unsigned char color1, unsigned char color2);
// Nonzero puts sprite `n` behind the background graphics.
void c64_sprite_behind(unsigned char n, unsigned char behind);
// Sprite-sprite ($D01E) and sprite-background ($D01F) collision bits; reading clears them.
unsigned char c64_sprite_collisions();
unsigned char c64_sprite_bg_collisions();
// Selects the 16K bank the VIC-II sees (0-3: $0000, $4000, $8000, $C000) through CIA 2 port A.
void c64_vic_bank(unsigned char bank);
// Sets $D018: screen memory at 1K block `screen` (0-15) and the character set or bitmap at 2K
// block `charset` (0-7) of the VIC bank. c64_set_hibase() tells the KERNAL screen editor which
// page CHROUT should write to (HIBASE, $0288).
void c64_vic_memory(unsigned char screen, unsigned char charset);
void c64_set_hibase(unsigned char page);
// Display modes: bitmap ($D011 bit 5), multicolor ($D016 bit 4), extended background color
// ($D011 bit 6); c64_screen_on(0) blanks the screen ($D011 bit 4).
void c64_bitmap_mode(unsigned char on);
void c64_multicolor_mode(unsigned char on);
void c64_extended_color_mode(unsigned char on);
void c64_screen_on(unsigned char on);
// Light pen position latched by the VIC-II ($D013 * 2, $D014).
unsigned int c64_lightpen_x();
unsigned char c64_lightpen_y();

// --- c64_cia.lib: joysticks, paddles, time of day -----------------------------------------------

// Control port `port` (1 or 2) joystick state, active-high: the C64_JOY_* bits below. Port 1 is
// CIA 1 port B ($DC01), port 2 CIA 1 port A ($DC00).
unsigned char c64_joystick(unsigned char port);
// Paddle `paddle` (0 = X, 1 = Y) on control port `port` (1 or 2): selects the port through CIA 1
// port A bits 6-7 with interrupts off, waits for the SID to sample it and reads POTX/POTY.
unsigned char c64_paddle(unsigned char port, unsigned char paddle);
// Nonzero while paddle `paddle`'s fire button on control port `port` is down (bit 2 for X, bit 3
// for Y, of the port's joystick lines).
unsigned char c64_paddle_fire(unsigned char port, unsigned char paddle);
// CIA 1 time-of-day clock, in BCD: `t` is hours (bit 7 PM), minutes, seconds, tenths. Reading
// starts with the hours, which latches the clock until the tenths are read; writing starts with
// the hours, which stops the clock until the tenths are written.
void c64_tod_read(unsigned char *t);
void c64_tod_write(unsigned char *t);
// Reads/writes CIA register `reg` (0-15) of CIA `cia` (1 at $DC00, 2 at $DD00).
unsigned char c64_cia_read(unsigned char cia, unsigned char reg);
void c64_cia_write(unsigned char cia, unsigned char reg, unsigned char value);

#define C64_JOY_UP 0x01
#define C64_JOY_DOWN 0x02
#define C64_JOY_LEFT 0x04
#define C64_JOY_RIGHT 0x08
#define C64_JOY_FIRE 0x10

#endif
