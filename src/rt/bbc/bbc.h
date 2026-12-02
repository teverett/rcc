#ifndef RCC_RT_BBC_H
#define RCC_RT_BBC_H

// BBC Micro (Acorn) runtime library for rcc's 6502 backend (--target=6502), built on the MOS
// (Machine Operating System) calls documented in Acorn's BBC Microcomputer User Guide and the
// BBC Microcomputer Advanced User Guide (AUG). Every call is a `JSR` to its fixed entry point in
// the top page of the OS ROM; MOS itself then indirects most of them through a vector in page 2:
//   OSWRCH $FFEE (WRCHV $020E), OSASCI $FFE3, OSNEWL $FFE7      - character output
//   OSRDCH $FFE0 (RDCHV $0210)                                  - character input
//   OSBYTE $FFF4 (BYTEV $020A), OSWORD $FFF1 (WORDV $020C)       - system/hardware calls
//   OSCLI  $FFF7 (CLIV $0208)                                   - `*` commands
//   OSFILE $FFDD (FILEV $0212), OSARGS $FFDA (ARGSV $0214), OSBGET $FFD7 (BGETV $0216),
//   OSBPUT $FFD4 (BPUTV $0218), OSGBPB $FFD1 (GBPBV $021A), OSFIND $FFCE (FINDV $021C)
//
// Every value passed between C and an `asm { }` block goes through a global, since only a global
// has a fixed address an asm block can name. None of these functions are reentrant (they share
// the staging globals). MOS takes a block or string address split across X (low byte) and Y
// (high byte), loaded with `ldxi label`/`ldyi_hi label`; a run-time byte such as a file handle is
// loaded with absolute `ldx`/`ldy`, and results MOS returns in X or Y are stored back with
// absolute `stx`/`sty`. OSARGS's control block must be in zero page: this library uses
// $70-$73, part of the language area BASIC leaves to user programs.
//
// The OS calls the AUG marks as not documented by Acorn (NVWRCH $FFCB, NVRDCH $FFC8, GSINIT
// $FFC2, GSREAD $FFC5, OSEVEN $FFBF, OSRDRM $FFB9, and OSBYTE &A0, "read VDU variable") are not
// wrapped.
//
// The library is five objects, so a program links only what it uses (the linker keeps every
// byte of every object it is given, and a BBC Micro program at PAGE $1900 has at most $1900-$7BFF
// in MODE 7). Each section below names its object; every object needs bbc.lib.
//   bbc.lib       character output, the basic VDU sequences, OSRDCH, OSBYTE, Escape, OSCLI
//   bbc_vdu.lib   the other VDU sequences
//   bbc_sys.lib   OSBYTE system reads, INKEY and key scans, ADVAL, buffers, the 1 MHz bus
//   bbc_word.lib  OSWORD: line input, clocks, sound, memory and graphics reads
//   bbc_file.lib  OSFIND, OSBGET, OSBPUT, OSFILE
//   bbc_args.lib  OSARGS, OSGBPB
// For a single-file `--format=raw`/`ssd` build, `#include` the .c files a program needs instead.
//
// rcc's 6502 frame storage starts at $0200, on MOS's page-2 vectors - see docs/known-bugs.md.

// --- bbc.lib: character output and the basic VDU sequences --------------------------------------

// Writes one character (or VDU code byte) via OSWRCH.
void bbc_oswrch(unsigned char c);
void bbc_puts(char *s);
// Writes one character via OSASCI: a carriage return is written as LF then CR.
void bbc_osasci(unsigned char c);
// Writes LF then CR via OSNEWL.
void bbc_newline();
// Writes a 16-bit VDU parameter, low byte first.
void bbc_vdu_word(int v);
void bbc_cls();                                      // VDU 12
void bbc_home();                                     // VDU 30
void bbc_mode(unsigned char mode);                   // VDU 22,mode
void bbc_gotoxy(unsigned char x, unsigned char y);   // VDU 31,x,y
void bbc_textcolour(unsigned char colour);           // VDU 17,colour (BASIC COLOUR)
void bbc_graphicscolour(unsigned char mode, unsigned char colour);  // VDU 18,mode,colour (GCOL)
// VDU 25,code,x;y; (BASIC PLOT).
void bbc_plot(unsigned char code, int x, int y);
void bbc_move(int x, int y);                         // PLOT 4
void bbc_draw(int x, int y);                         // PLOT 5

// --- bbc.lib: keyboard, OSBYTE, Escape, OSCLI ---------------------------------------------------

// Blocks until a character is available and returns it, via OSRDCH.
unsigned char bbc_osrdch();
unsigned char bbc_getch();
// Nonzero if the most recent bbc_osrdch() returned with carry set (an error or Escape; on
// Escape the character is 27 and the condition must be acknowledged).
unsigned char bbc_osrdch_error();
// Keyboard auto-repeat delay and interval in centiseconds, via OSBYTE 11/12.
void bbc_set_key_repeat_delay(unsigned char n);
void bbc_set_key_repeat_rate(unsigned char n);

// Issues OSBYTE with A = `a`, X = `x`, Y = `y` and returns X on exit, the register most calls
// return their result in (A is preserved by nearly every call). bbc_osbyte_y() and
// bbc_osbyte_carry() return the Y register and carry flag of the same call. For the read/write
// calls &A6-&FF the new value is (old AND y) EOR x and X returns the old value.
unsigned char bbc_osbyte(unsigned char a, unsigned char x, unsigned char y);
unsigned char bbc_osbyte_y();
unsigned char bbc_osbyte_carry();
// OSBYTE &0F: `cls` 0 flushes every buffer, nonzero only the current input buffer.
void bbc_flush_buffer_class(unsigned char cls);
// Flushes buffer `buf` via OSBYTE &15: 0 keyboard, 1 RS423 input, 2 RS423 output, 3 printer,
// 4-7 sound channels 0-3, 8 speech.
void bbc_flush_buffer(unsigned char buf);
void bbc_wait_vsync();                               // OSBYTE &13

// Nonzero if an Escape condition is pending (bit 7 of zero-page &FF, which the AUG says programs
// should poll).
unsigned char bbc_escape_pending();
// Acknowledges an Escape condition via OSBYTE &7E (flushing buffers and closing any *EXEC file).
// Returns nonzero if the condition was cleared.
unsigned char bbc_acknowledge_escape();
void bbc_clear_escape();                             // OSBYTE &7C
void bbc_set_escape();                               // OSBYTE &7D
// Enables (on nonzero) or disables the Escape key, via bit 0 of OSBYTE &C8.
void bbc_escape_enable(unsigned char on);
// Makes Escape return ASCII 27 like an ordinary key (on nonzero) instead of raising an Escape
// condition, via OSBYTE &E5.
void bbc_escape_as_ascii(unsigned char on);

// Runs `cmd` (up to 79 characters) as a `*` command via OSCLI.
void bbc_oscli(char *cmd);

// --- bbc_vdu.lib: the other VDU sequences -------------------------------------------------------

void bbc_clg();                                      // VDU 16
void bbc_bell();                                     // VDU 7
// VDU 19,logical,physical,0,0,0.
void bbc_palette(unsigned char logical, unsigned char physical);
// VDU 28,left,bottom,right,top (character cells).
void bbc_text_window(unsigned char left, unsigned char bottom, unsigned char right, unsigned char top);
// VDU 24,left;bottom;right;top; (graphics coordinates).
void bbc_graphics_window(int left, int bottom, int right, int top);
void bbc_reset_windows();                            // VDU 26
void bbc_graphics_origin(int x, int y);              // VDU 29,x;y;
// VDU 23,c,def[0..7]: redefines character c from 8 row bytes, top row first.
void bbc_define_char(unsigned char c, unsigned char *def);
// VDU 23,1,on,0,0,0,0,0,0,0: shows (on nonzero) or hides the text cursor.
void bbc_cursor(unsigned char on);
// VDU 5 (on nonzero: text at the graphics cursor) or VDU 4 (text at the text cursor).
void bbc_text_at_graphics(unsigned char on);
void bbc_printer(unsigned char on);                  // VDU 2 / VDU 3
void bbc_paged_mode(unsigned char on);               // VDU 14 / VDU 15
void bbc_vdu_enable(unsigned char on);               // VDU 6 / VDU 21

// --- bbc_sys.lib: OSBYTE keyboard, system, buffer, 1 MHz bus and ADVAL calls --------------------

#define BBC_INKEY_TIMEOUT (-1)
#define BBC_INKEY_ESCAPE (-2)
// Waits up to `centiseconds` (0-32767) for a key, via OSBYTE &81 (BASIC INKEY). Returns the key,
// BBC_INKEY_TIMEOUT, or BBC_INKEY_ESCAPE.
int bbc_inkey(int centiseconds);
// Nonzero if the key with negative INKEY number `inkey` (-1 SHIFT, -2 CTRL, ...; see the User
// Guide's key table) is held down, via OSBYTE &81 with Y = &FF.
unsigned char bbc_key_pressed(int inkey);
unsigned char bbc_shift_pressed();
unsigned char bbc_ctrl_pressed();
// Scans the keyboard from internal key number `from` upwards, via OSBYTE &79. Returns the
// internal key number of a pressed key, or 255 if none.
unsigned char bbc_key_scan(unsigned char from);
// Cursor key behaviour via OSBYTE 4: 0 editing (default), 1 codes &87-&8B, 2 soft keys 11-15.
void bbc_cursor_editing(unsigned char mode);

// OS version via OSBYTE 0 (0 = OS 1.00, 1 = OS 1.20).
unsigned char bbc_os_version();
// Input stream via OSBYTE 2 (0 keyboard, 1 RS423, 2 keyboard with RS423 enabled).
void bbc_select_input(unsigned char n);
// Output stream bit mask via OSBYTE 3.
void bbc_select_output(unsigned char n);
unsigned char bbc_vdu_status();                      // OSBYTE &75
void bbc_close_spool_exec();                         // OSBYTE &77
// OSBYTE &83/&84/&85: OSHWM (BASIC's PAGE), HIMEM, and HIMEM if MODE `mode` were selected.
int bbc_oshwm();
int bbc_himem();
int bbc_mode_himem(unsigned char mode);
// Text cursor column/row via OSBYTE &86 (BASIC POS/VPOS).
unsigned char bbc_pos();
unsigned char bbc_vpos();
// Character at the text cursor (0 if unrecognised) and the current screen MODE, via OSBYTE &87.
unsigned char bbc_char_at_cursor();
unsigned char bbc_screen_mode();
// Enables (on nonzero) or suppresses all sound output, via OSBYTE &D2.
void bbc_sound_enable(unsigned char on);

// Inserts `c` into buffer `buf` (numbers as bbc_flush_buffer()), via OSBYTE &8A.
void bbc_buffer_insert(unsigned char buf, unsigned char c);
// Removes and returns the next byte of buffer `buf`, or -1 if it is empty, via OSBYTE &91.
int bbc_buffer_remove(unsigned char buf);
// Characters waiting in input buffer `buf`, or free spaces in output buffer `buf`, via OSBYTE
// &80 with a negative X.
unsigned char bbc_buffer_count(unsigned char buf);

// Reads/writes byte `offset` of the 1 MHz bus pages FRED (&FC00), JIM (&FD00) and SHEILA
// (&FE00), via OSBYTE &92-&97.
unsigned char bbc_fred_read(unsigned char offset);
void bbc_fred_write(unsigned char offset, unsigned char value);
unsigned char bbc_jim_read(unsigned char offset);
void bbc_jim_write(unsigned char offset, unsigned char value);
unsigned char bbc_sheila_read(unsigned char offset);
void bbc_sheila_write(unsigned char offset, unsigned char value);

// Number of ADC channels sampled (0-4), via OSBYTE 16.
void bbc_adc_channels(unsigned char n);
// Forces a conversion on channel 1-4, via OSBYTE 17.
void bbc_adc_start(unsigned char channel);
// Last converted value (0-65520) of channel 1-4, via OSBYTE &80 (BASIC ADVAL).
int bbc_adval(unsigned char channel);
// Fire buttons (bit 0 left, bit 1 right) via OSBYTE &80 with X = 0.
unsigned char bbc_adval_buttons();
// Channel that last completed a conversion (0 if none) via OSBYTE &80 with X = 0.
unsigned char bbc_adval_last_channel();

// --- bbc_word.lib: OSWORD -----------------------------------------------------------------------

// Reads a line of up to `max` characters into `buf` via OSWORD 0, with MOS's line editing
// (DELETE, CTRL-U). `buf` must hold max+1 bytes; the line is stored NUL-terminated without its
// carriage return. Returns the line length, or -1 if Escape ended input.
int bbc_readline(char *buf, unsigned char max);

// The low 32 bits of the centisecond system clock (BASIC TIME) via OSWORD 1, and setting it via
// OSWORD 2 (the fifth byte is written as 0).
long bbc_time();
void bbc_set_time(long t);
// The low 32 bits of the interval timer via OSWORD 3, and setting it via OSWORD 4.
long bbc_interval_timer();
void bbc_set_interval_timer(long t);

// Reads/writes one byte of I/O processor memory (across the Tube if present), via OSWORD 5/6.
unsigned char bbc_io_read(int addr);
void bbc_io_write(int addr, unsigned char value);

// SOUND channel,amplitude,pitch,duration via OSWORD 7.
void bbc_sound(int channel, int amplitude, int pitch, int duration);
// ENVELOPE with BASIC's 14 parameters, in order, via OSWORD 8.
void bbc_envelope(unsigned char n, unsigned char t, unsigned char ps1, unsigned char ps2, unsigned char ps3,
                  unsigned char ns1, unsigned char ns2, unsigned char ns3, unsigned char ar, unsigned char dr,
                  unsigned char sr, unsigned char rr, unsigned char targetAmp, unsigned char repeats);

// Logical colour of the pixel at graphics coordinates (x, y), or 255 if off screen, via OSWORD 9
// (BASIC POINT).
unsigned char bbc_point(int x, int y);
// Copies character c's 8 definition rows, top first, into def[0..7], via OSWORD 10.
void bbc_read_char_def(unsigned char c, unsigned char *def);
// Physical colour of logical colour `logical`, via OSWORD 11.
unsigned char bbc_read_palette(unsigned char logical);
// Sets logical colour `logical` to physical colour `physical` via OSWORD 12 (VDU 19 without
// going through the VDU queue).
void bbc_write_palette(unsigned char logical, unsigned char physical);
// Reads the current and previous graphics cursor positions via OSWORD 13; the accessors return
// the values from the most recent call.
void bbc_read_graphics_cursor();
int bbc_graphics_cursor_x();
int bbc_graphics_cursor_y();
int bbc_graphics_previous_x();
int bbc_graphics_previous_y();

// --- bbc_file.lib: OSFIND, OSBGET, OSBPUT, OSFILE -----------------------------------------------

// OSFIND's open modes.
#define BBC_OPEN_INPUT 0x40
#define BBC_OPEN_OUTPUT 0x80
#define BBC_OPEN_UPDATE 0xC0

// Opens `name` (up to 38 characters) via OSFIND. Returns the file handle, 0 if the open failed.
unsigned char bbc_osfind_open(char *name, unsigned char mode);
// Closes `handle` via OSFIND (0 closes every open file).
void bbc_osfind_close(unsigned char handle);
// Reads one byte from `handle` via OSBGET; bbc_osbget_eof() is then nonzero if end of file was
// reached and the byte is invalid.
unsigned char bbc_osbget(unsigned char handle);
unsigned char bbc_osbget_eof();
void bbc_osbput(unsigned char handle, unsigned char b);
// Nonzero if `handle` is at end of file, via OSBYTE &7F.
unsigned char bbc_eof(unsigned char handle);

// OSFILE. Each returns the object type (0 not found, 1 file, 2 directory).
// Saves [start, end) as `name` with the given load and execution addresses (function 0).
unsigned char bbc_osfile_save(char *name, int start, int end, int loadAddr, int execAddr);
// Loads `name` at its own load address (function &FF with XY+6 nonzero).
unsigned char bbc_osfile_load(char *name);
// Loads `name` at `addr` (function &FF with XY+6 zero).
unsigned char bbc_osfile_load_at(char *name, int addr);
// Reads `name`'s catalogue entry (function 5) into the accessors below.
unsigned char bbc_osfile_info(char *name);
unsigned char bbc_osfile_delete(char *name);         // function 6
// Rewrite catalogue fields of an existing file: all of them (1), the load address (2), the
// execution address (3), the attributes (4).
unsigned char bbc_osfile_write_info(char *name, int loadAddr, int execAddr, unsigned char attributes);
unsigned char bbc_osfile_set_load(char *name, int loadAddr);
unsigned char bbc_osfile_set_exec(char *name, int execAddr);
unsigned char bbc_osfile_set_attributes(char *name, unsigned char attributes);
// Fields of the OSFILE control block after the most recent call. Length and attributes are valid
// after functions 5 and &FF. Attribute bits set mean: 0 not readable, 1 not writable, 2 not
// executable, 3 not deletable (bits 4-7 the same for other users).
int bbc_osfile_load_address();
int bbc_osfile_exec_address();
int bbc_osfile_length();
unsigned char bbc_osfile_attributes();

// --- bbc_args.lib: OSARGS and OSGBPB ------------------------------------------------------------

// OSARGS: the current filing system number (0 none, 1/2 cassette, 3 ROM, 4 disc, 5 Econet,
// 6 Telesoftware); a file's sequential pointer (PTR#) and length (EXT#); and flushing one file
// (`handle` nonzero) or every file (0) to the media.
unsigned char bbc_filing_system();
long bbc_osargs_ptr(unsigned char handle);
void bbc_osargs_set_ptr(unsigned char handle, long ptr);
long bbc_osargs_ext(unsigned char handle);
void bbc_osargs_flush(unsigned char handle);
// Address of the rest of the command line that *RUN or a *command passed, via OSARGS A=1.
int bbc_command_tail();

// OSGBPB transfers between `handle` and the plain address `bufAddr`. The `_at` forms (functions
// 1 and 3) first move the file's pointer to `ptr`; the others (2 and 4) use its current pointer.
// The read forms return the number of bytes not transferred (nonzero at end of file).
void bbc_osgbpb_write(unsigned char handle, int bufAddr, int count);
int bbc_osgbpb_read(unsigned char handle, int bufAddr, int count);
void bbc_osgbpb_write_at(unsigned char handle, int bufAddr, int count, long ptr);
int bbc_osgbpb_read_at(unsigned char handle, int bufAddr, int count, long ptr);
// OSGBPB 5-7 write length-prefixed strings to `bufAddr`: the media title and boot option (5);
// the current device and directory (6); the library device and directory (7). Each returns
// nonzero if the call failed.
unsigned char bbc_osgbpb_title(int bufAddr);
unsigned char bbc_osgbpb_dir(int bufAddr);
unsigned char bbc_osgbpb_lib(int bufAddr);
// OSGBPB 8: writes up to `count` length-prefixed names from the current directory to `bufAddr`,
// starting at entry `start` (0 for the first call). Returns the number of names not transferred;
// bbc_osgbpb_next() is the `start` for the following call.
int bbc_osgbpb_names(int bufAddr, int count, long start);
long bbc_osgbpb_next();

#endif
