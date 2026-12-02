#ifndef RCC_RT_ATARI400_H
#define RCC_RT_ATARI400_H

// Atari 400/800 runtime library for rcc's 6502 backend (--target=6502).
//
// Four objects:
//   atari400.c     - text output and input on the screen editor (IOCB 0, E:),
//                    the cursor, the keyboard buffer and PEEK/POKE.
//   atari400_cio.c - CIO (Central I/O, CIOV $E456) on any IOCB: files on disk
//                    (D:) or cassette (C:), the keyboard handler (K:), line
//                    input and the XIO disk commands.
//   atari400_gfx.c - graphics modes, plotting and line drawing through the
//                    screen handler (S:), and the color registers.
//   atari400_hw.c  - POKEY sound, joysticks/paddles/console keys, the
//                    real-time clock, and SIO (SIOV $E459) sector access.
// atari400_cio.c, atari400_gfx.c and atari400_hw.c call into atari400.c, and
// atari400_gfx.c into atari400_cio.c. rcc's linker keeps or drops whole
// objects, so a program only carries the objects it links.
//
// CIO takes the IOCB number times 16 in X and the command in that IOCB's
// ICCOM cell; it returns the status in Y (1 = success, 2/3 = success with a
// warning, 128 and up = error) and, for a single-byte GET, the byte in A.
// The wrappers stage registers through globals immediately around an
// `asm { ... }` block, because a C local/parameter has no fixed address an
// asm block's text could name; only a global does (see M6502Codegen.h's
// `label()`).
//
// Text is ATASCII: a line ends with ATASCII 155 ($9B), not CR/LF.
//
// Addresses passed as `int` are untyped addresses (see docs/language.md's
// "a plain `int` used as an untyped address"), not typed pointers.

#define ATARI_EOL 155

// OPEN aux1 values.
#define ATARI_READ 4
#define ATARI_DIRECTORY 6
#define ATARI_WRITE 8
#define ATARI_APPEND 9
#define ATARI_UPDATE 12

// CIO status codes.
#define ATARI_OK 1
#define ATARI_TRUNCATED 137
#define ATARI_EOF 136

// ---------------------------------------------------------------------------
// Memory (atari400.c).

unsigned char atari_peek(unsigned int addr);
void atari_poke(unsigned int addr, unsigned char v);
// The address `p` points at, as an untyped address.
int atari_addr(unsigned char *p);

// ---------------------------------------------------------------------------
// CIO (atari400_cio.c). `iocb` is 0-7. IOCB 0 is the screen editor, which the OS
// opens at power-up. Every call returns the CIO status, which
// atari_last_status() also returns until the next call.

unsigned char atari_last_status();
// Stores `cmd` in the IOCB's ICCOM and calls CIOV with X = iocb * 16 and
// A = `a`. Every other IOCB field must already be set.
unsigned char atari_cio(unsigned char iocb, unsigned char cmd, unsigned char a);
// The byte count CIO stores back into ICBLL/ICBLH after a GET or PUT.
int atari_cio_count(unsigned char iocb);

// OPEN (3): opens the device/file spec `spec` (for example "D1:DATA.TXT",
// "C:", "P:", "K:") with aux1 = mode (ATARI_READ etc.) and aux2.
unsigned char atari_open(unsigned char iocb, char *spec, unsigned char aux1, unsigned char aux2);
// CLOSE (12).
unsigned char atari_close(unsigned char iocb);
// GET RECORD (5): reads up to `len` bytes, stopping after an ATASCII EOL.
// A line longer than `len` returns ATARI_TRUNCATED.
unsigned char atari_get_record(unsigned char iocb, unsigned char *buf, int len);
// GET CHARACTERS (7): reads `len` bytes (fewer at end of file, which returns
// ATARI_EOF). `len` must not be 0.
unsigned char atari_get_chars(unsigned char iocb, unsigned char *buf, int len);
// PUT RECORD (9): writes up to `len` bytes, stopping after an ATASCII EOL;
// CIO appends an EOL if none was found within `len`.
unsigned char atari_put_record(unsigned char iocb, unsigned char *buf, int len);
// PUT CHARACTERS (11): writes `len` bytes. `len` must not be 0.
unsigned char atari_put_chars(unsigned char iocb, unsigned char *buf, int len);
// GET CHARACTERS / PUT CHARACTERS with a zero buffer length, which passes
// one byte through A. atari_get_byte() returns -1 on an error status.
int atari_get_byte(unsigned char iocb);
unsigned char atari_put_byte(unsigned char iocb, unsigned char c);
// STATUS (13) of an open IOCB.
unsigned char atari_status(unsigned char iocb);
// Any command 14 and up (XIO): sets ICBAL/ICBAH to `spec` (copied with an
// EOL), ICAX1 = aux1, ICAX2 = aux2, then calls CIO. `iocb` must be closed
// for the file-management commands below.
unsigned char atari_xio(unsigned char cmd, unsigned char iocb, unsigned char aux1, unsigned char aux2, char *spec);
// DOS file management through XIO on `iocb`: RENAME (32; spec
// "D1:OLD,NEW"), DELETE (33), LOCK (35), UNLOCK (36) and FORMAT (254; spec
// "D1:").
unsigned char atari_rename(unsigned char iocb, char *spec);
unsigned char atari_delete(unsigned char iocb, char *spec);
unsigned char atari_lock(unsigned char iocb, char *spec);
unsigned char atari_unlock(unsigned char iocb, char *spec);
unsigned char atari_format(unsigned char iocb, char *spec);
// NOTE (38) stores an open disk file's position in ICAX3/ICAX4 (sector) and
// ICAX5 (byte within it); atari_note_sector()/atari_note_byte() read them.
// POINT (37) moves the file to a position NOTE returned.
unsigned char atari_note(unsigned char iocb);
int atari_note_sector(unsigned char iocb);
unsigned char atari_note_byte(unsigned char iocb);
unsigned char atari_point(unsigned char iocb, int sector, unsigned char byte);

// ---------------------------------------------------------------------------
// Screen editor and keyboard (atari400.c, except atari_getline() and
// atari_getkey(), which are in atari400_cio.c).

// Prints one ATASCII character through IOCB 0.
void atari_putch(unsigned char c);
// Prints a NUL-terminated string one character at a time.
void atari_puts(char *s);
// Prints an ATASCII EOL, moving the cursor to the start of the next line.
void atari_crout();
// Clears the screen and homes the cursor (ATASCII 125).
void atari_clrscr();
// Rings the console buzzer (ATASCII 253).
void atari_bell();
// Reads one character from IOCB 0. The screen editor is line-buffered: the
// first call waits for the user to finish a line with RETURN, then each call
// returns the next character of that line, ending with ATARI_EOL.
unsigned char atari_getch();
// Reads a line from IOCB 0 into `buf` (at most `len` - 1 characters), with
// the EOL replaced by NUL, and returns its length.
int atari_getline(unsigned char *buf, int len);
// Waits for one keystroke and returns it in ATASCII, without echo, through
// the keyboard handler (K:), which this opens on IOCB 7 on first use.
unsigned char atari_getkey();
// Non-zero when a key is waiting (CH, $02FC, is not $FF).
unsigned char atari_keypressed();
// Discards a waiting key (CH = $FF).
void atari_clearkey();
// Moves the cursor to column `col`, row `row` (COLCRS $55/$56, ROWCRS $54).
// The screen editor uses them on its next character.
void atari_position(int col, unsigned char row);
// The cursor's column (COLCRS) and row (ROWCRS).
int atari_cursor_col();
unsigned char atari_cursor_row();
// Hides (0) or shows (non-zero) the text cursor (CRSINH, $02F0); takes
// effect when the cursor next moves.
void atari_cursor(unsigned char visible);
// Sets the screen editor's left and right margins (LMARGN $52, RMARGN $53).
void atari_margins(unsigned char left, unsigned char right);

// ---------------------------------------------------------------------------
// Graphics (atari400_gfx.c), through the screen handler (S:) on IOCB 6, the
// same way Atari BASIC's GRAPHICS/PLOT/DRAWTO do.

// Opens S: in graphics mode `mode & 15`. Add 16 for a full screen without the
// four-line text window and 32 to keep the screen memory's old contents.
unsigned char atari_graphics(unsigned char mode);
// Sets the color (0-3, or a character in mode 0-2) atari_plot()/
// atari_drawto() use.
void atari_color(unsigned char c);
// Plots one point at column `x`, row `y`.
unsigned char atari_plot(int x, unsigned char y);
// Draws a line from the last point plotted or drawn to (x, y) (XIO 17;
// ATACHR, $02FB, holds the color).
unsigned char atari_drawto(int x, unsigned char y);
// Draws a line to (x, y) like atari_drawto(), filling each row to its right
// with `fill` until a non-zero point (XIO 18; FILDAT, $02FD).
unsigned char atari_fill(int x, unsigned char y, unsigned char fill);
// The color of the point at (x, y), or -1 on an error.
int atari_locate(int x, unsigned char y);
// Sets color register `reg` (0-3 = playfield COLOR0-COLOR3, 4 = background
// COLOR4; shadows $02C4-$02C8) to hue (0-15) and luminance (0-14, even).
// The OS copies the shadows to GTIA every vertical blank.
void atari_setcolor(unsigned char reg, unsigned char hue, unsigned char lum);
// Sets player/missile color `n` (0-3; PCOLR0-PCOLR3, $02C0-$02C3).
void atari_setpcolor(unsigned char n, unsigned char hue, unsigned char lum);
// The address of screen memory (SAVMSC, $58/$59) and of the ANTIC display
// list (SDLSTL, $0230/$0231) of the current mode.
int atari_screen_addr();
int atari_dlist_addr();

// ---------------------------------------------------------------------------
// Sound, controllers, clock and SIO (atari400_hw.c).

// Sets POKEY voice `voice` (0-3): AUDFn = pitch (higher is lower),
// AUDCn = distortion (0-15, even values; 10 is a pure tone) * 16 + volume
// (0-15). Also sets AUDCTL = 0 and SKCTL = 3, as Atari BASIC's SOUND does.
void atari_sound(unsigned char voice, unsigned char pitch, unsigned char distortion, unsigned char volume);
// Silences all four voices (AUDC1-AUDC4 = 0).
void atari_sound_off();
// Writes POKEY's AUDCTL ($D208): clock base, filters and 16-bit voice pairs.
void atari_audctl(unsigned char v);
// Joystick `n` (0-3, STICK0-STICK3 $0278-$027B): 15 centered, bits 0-3 clear
// for up/down/left/right.
unsigned char atari_stick(unsigned char n);
// Joystick trigger `n` (0-3, STRIG0-STRIG3 $0284-$0287): 0 while pressed.
unsigned char atari_strig(unsigned char n);
// Paddle `n` (0-7, PADDL0-PADDL7 $0270-$0277): 1-228.
unsigned char atari_paddle(unsigned char n);
// Paddle trigger `n` (0-7, PTRIG0-PTRIG7 $027C-$0283): 0 while pressed.
unsigned char atari_ptrig(unsigned char n);
// The console keys (CONSOL, $D01F, bits 0-2 = START/SELECT/OPTION), a bit
// clear while its key is held: 7 when none is.
unsigned char atari_consol();
// The low byte of the real-time clock (RTCLOK+2, $14), which the vertical
// blank interrupt increments 60 (NTSC) or 50 (PAL) times a second.
unsigned char atari_jiffy();
// Waits `n` vertical blanks.
void atari_delay(unsigned char n);
// One SIO command through the device control block ($0300-$030B) and SIOV:
// device ID `device` ($31 = disk), unit, command, direction (0x40 = read,
// 0x80 = write, 0 = none), buffer, byte count and aux1/aux2 (`aux`, little
// endian). Returns the SIO status.
unsigned char atari_sio(unsigned char device, unsigned char unit, unsigned char cmd, unsigned char dir,
                        unsigned char *buf, int len, int aux);
// Reads / writes (with verify) 128-byte sector `sector` (1-720) of disk
// drive `drive` (1-4).
unsigned char atari_read_sector(unsigned char drive, int sector, unsigned char *buf);
unsigned char atari_write_sector(unsigned char drive, int sector, unsigned char *buf);
// Reads drive `drive`'s 4-byte status ('S') into `buf`.
unsigned char atari_drive_status(unsigned char drive, unsigned char *buf);

#endif
