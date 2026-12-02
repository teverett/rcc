#ifndef RCC_RT_MSX_H
#define RCC_RT_MSX_H

// MSX runtime for rcc's Z80 backend (--target=z80-msx, --format=msxrom). The program starts from
// the cartridge header's INIT vector with the MSX BIOS ROM still in page 0 (see
// codegen/z80/Z80MsxEntry.h), so every primitive here is a plain `call` to a documented BIOS
// entry point. Addresses and register conventions come from the MSX2 Technical Handbook's BIOS
// listing (Appendix 1), using only MAIN-ROM entries MSX1 machines also have, cross-checked against
// the MSX Red Book's ROM BIOS chapter. Work-area addresses (FORCLR, SCRMOD, JIFFY, BUF) come from
// the Handbook's Appendix 4 and the Red Book's memory map chapter.
//
// A C expression can't name a Z80 register, so each function stages its operands through the
// globals in msx.c and loads them into registers inside an `asm { }` block right before the call.

// --- Console and screen text -----------------------------------------------

// Displays one character (CHPUT, $00A2), interpreting control codes and escape sequences.
void msx_putc(char c);
// Writes a NUL-terminated string, one msx_putc() call per character.
void msx_puts(char *s);
// Waits for a key and returns its character code (CHGET, $009F).
char msx_getc();
// 1 when a character is waiting in the keyboard buffer, else 0 (CHSNS, $009C).
unsigned char msx_kbhit();
// Empties the keyboard buffer (KILBUF, $0156).
void msx_kill_buffer();
// Clears the screen in the current mode (CLS, $00C3).
void msx_cls();
// Moves the text cursor (POSIT, $00C6). The home position is column 1, row 1.
void msx_locate(unsigned char column, unsigned char row);
// Sounds the beep (BEEP, $00C0).
void msx_beep();
// 1 while CTRL and STOP are both held, else 0 (BREAKX, $00B7).
unsigned char msx_break_pressed();
// Restores the function-key texts to their defaults (INIFNK, $003E).
void msx_init_fnkeys();
// Shows (DSPFNK, $00CF) or hides (ERAFNK, $00CC) the function-key line.
void msx_show_fnkeys();
void msx_hide_fnkeys();

// --- Keyboard and joystick ---------------------------------------------------

// The keyboard matrix row `row` (SNSMAT, $0141); a pressed key's bit is 0.
unsigned char msx_keyboard_row(unsigned char row);

// msx_joystick()'s direction codes: the value of BASIC's STICK() function (the Handbook's
// Chapter 5 section 5.2 says GTSTCK returns the same value as STICK; The Complete MSX
// Programmer's Guide's STICK page gives the codes, clockwise from up).
#define MSX_STICK_CENTER 0
#define MSX_STICK_UP 1
#define MSX_STICK_UP_RIGHT 2
#define MSX_STICK_RIGHT 3
#define MSX_STICK_DOWN_RIGHT 4
#define MSX_STICK_DOWN 5
#define MSX_STICK_DOWN_LEFT 6
#define MSX_STICK_LEFT 7
#define MSX_STICK_UP_LEFT 8

// The direction of the cursor keys (`stick` 0) or joystick 1 or 2 (GTSTCK, $00D5), as one of the
// MSX_STICK_* codes.
unsigned char msx_joystick(unsigned char stick);
// 1 while a trigger is held, else 0 (GTTRIG, $00D8). `trigger`: 0 the space bar, 1/2 button A
// of joystick 1/2, 3/4 button B of joystick 1/2.
unsigned char msx_trigger(unsigned char trigger);
// The value (0-255) of paddle `paddle`, 1-12 (GTPDL, $00DE); odd numbers are on port 1, even on
// port 2.
unsigned char msx_paddle(unsigned char paddle);
// Touch pad access (GTPAD, $00DB). `function` 0-3 is port 1, 4-7 port 2: 0 returns 255 while the
// pad is touched (and latches its position), 1 the X and 2 the Y of the latched position, 3 returns
// 255 while the pad's switch is pressed.
unsigned char msx_touchpad(unsigned char function);

// --- VDP (TMS9918A) ----------------------------------------------------------

// Writes `value` to VDP register `reg` (WRTVDP, $0047).
void msx_vdp_write_reg(unsigned char reg, unsigned char value);
// The VDP status register (RDVDP, $013E).
unsigned char msx_vdp_status();
// Writes or reads one VRAM byte (WRTVRM, $004D / RDVRM, $004A). Only the low 14 address bits
// are used.
void msx_vram_write(unsigned int addr, unsigned char value);
unsigned char msx_vram_read(unsigned int addr);
// Fills `count` VRAM bytes from `addr` with `value` (FILVRM, $0056).
void msx_vram_fill(unsigned int addr, unsigned char value, unsigned int count);
// Copies `count` bytes from RAM to VRAM (LDIRVM, $005C) or from VRAM to RAM (LDIRMV, $0059).
void msx_ram_to_vram(unsigned char *src, unsigned int vram_addr, unsigned int count);
void msx_vram_to_ram(unsigned int vram_addr, unsigned char *dst, unsigned int count);
// Turns the display off (DISSCR, $0041) or on (ENASCR, $0044).
void msx_screen_off();
void msx_screen_on();
// Switches to screen mode `mode` (CHGMOD, $005F): 0 TEXT1 (40x24 text), 1 GRAPHIC1 (32x24
// text), 2 GRAPHIC2 (high resolution), 3 MULTICOLOR.
void msx_screen_mode(unsigned char mode);
// Initializes each mode's VDP registers and VRAM tables: TEXT1 (INITXT, $006C), GRAPHIC1
// (INIT32, $006F), GRAPHIC2 (INIGRP, $0072), MULTICOLOR (INIMLT, $0075).
void msx_init_text_mode();
void msx_init_text32_mode();
void msx_init_graphics_mode();
void msx_init_multicolor_mode();
// Sets the foreground, background and border colors (0-15): stores them in FORCLR/BAKCLR/BDRCLR
// ($F3E9-$F3EB) and calls CHGCLR ($0062) with the current mode from SCRMOD ($FCAF) in A.
void msx_set_colors(unsigned char fg, unsigned char bg, unsigned char border);
// Draws a character at the graphics cursor in GRAPHIC2 or MULTICOLOR mode (GRPPRT, $008D).
void msx_graphics_putc(char c);

// --- Sprites -----------------------------------------------------------------

// Hides every sprite and clears the sprite patterns (CLRSPR, $0069).
void msx_clear_sprites();
// The VRAM address of sprite pattern `pattern` (CALPAT, $0084) and of sprite `sprite`'s
// attributes (CALATR, $0087).
unsigned int msx_sprite_pattern_addr(unsigned char pattern);
unsigned int msx_sprite_attr_addr(unsigned char sprite);
// The bytes in one sprite pattern: 8 for 8x8 sprites, 32 for 16x16 (GSPSIZ, $008A).
unsigned char msx_sprite_size();

// --- PSG (AY-3-8910) -----------------------------------------------------------

// Writes `value` to PSG register `reg` (WRTPSG, $0093).
void msx_psg_write(unsigned char reg, unsigned char value);
// Reads PSG register `reg` (RDPSG, $0096).
unsigned char msx_psg_read(unsigned char reg);
// Initializes the PSG (GICINI, $0090).
void msx_psg_init();
// Sets the 1-bit sound port (CHGSND, $0135): 0 off, nonzero on.
void msx_sound_bit(unsigned char on);

// --- Printer -------------------------------------------------------------------

// Sends one character to the printer (LPTOUT, $00A5); 1 on success, 0 when it failed.
unsigned char msx_lpt_putc(char c);
// 1 when the printer is ready, else 0 (LPTSTT, $00A8).
unsigned char msx_lpt_ready();

// --- Cassette ------------------------------------------------------------------

// Turns the motor on and reads a header block (TAPION, $00E1); 1 on success, 0 on failure.
unsigned char msx_tape_read_header();
// Reads one byte (TAPIN, $00E4); the byte, or -1 on failure.
int msx_tape_read();
// Ends reading (TAPIOF, $00E7).
void msx_tape_read_end();
// Turns the motor on and writes a header block, long when `long_header` is nonzero (TAPOON,
// $00EA); 1 on success, 0 on failure.
unsigned char msx_tape_write_header(unsigned char long_header);
// Writes one byte (TAPOUT, $00ED); 1 on success, 0 on failure.
unsigned char msx_tape_write(unsigned char value);
// Ends writing (TAPOOF, $00F0).
void msx_tape_write_end();
// Sets the motor (STMOTR, $00F3): 0 stop, 1 start, 255 toggle.
void msx_tape_motor(unsigned char code);

// --- System --------------------------------------------------------------------

// Sets the CAPS lamp (CHGCAP, $0132): 0 off, nonzero on.
void msx_caps_lamp(unsigned char on);
// The primary slot register (RSLREG, $0138): two bits per page, page 0 in bits 0-1.
unsigned char msx_primary_slots();
// Reads or writes one byte at `addr` in slot `slot` (RDSLT, $000C / WRSLT, $0014). `slot` is
// the BIOS slot ID: bits 0-1 the primary slot, bits 2-3 the secondary slot, bit 7 set when the
// primary slot is expanded. The BIOS returns from both with interrupts disabled.
unsigned char msx_slot_read(unsigned char slot, unsigned int addr);
void msx_slot_write(unsigned char slot, unsigned int addr, unsigned char value);
// JIFFY ($FC9E), the counter the BIOS interrupt handler increments once per VDP interrupt while
// interrupts are enabled.
unsigned int msx_jiffy();

#endif
