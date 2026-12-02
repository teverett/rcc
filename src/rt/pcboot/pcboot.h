#ifndef RCC_RT_PCBOOT_H
#define RCC_RT_PCBOOT_H

// Runtime library for rcc's `--target=i386-pcbios` backend: a program that boots itself off a
// real PC BIOS via `src/bootloader/i386pcbios/PcBiosBootSector.cpp` and runs in 32-bit flat
// protected mode. Real-mode BIOS calls (`INT 10h`/`13h`/`16h`, what `src/rt/pcbios/` wraps for
// the real-mode `--target=8086-dos`) aren't reachable once protected mode is entered, so this
// library talks to the VGA card directly: the 80x25 text-mode buffer the BIOS already leaves
// set up from POST, at its fixed physical address `0xB8000` - every character cell is 2 bytes
// (ASCII code, then an attribute byte: low nibble foreground color, high nibble background),
// identical on every CGA/EGA/VGA card and PC emulator, reachable as ordinary flat memory with no
// segment or BIOS call involved.
//
// There is no hardware text cursor here (moving the real blinking cursor needs `INT 10h`/`02h`,
// unreachable in protected mode) - `pcboot_set_cursor()` only moves where the next character
// prints, tracked in this library's own globals, not the blinking cell VGA hardware draws.
// `pcboot_putchar()` wraps at column 80 to the next row and wraps row 25 back to row 0 - there is
// no scrolling (scrolling the buffer up a row needs nothing BIOS can't already do without help,
// but keeping this library's scope to what `examples/i386-pcbios/` actually needs).
//
// Include this file directly (`#include "pcboot.c"`) for a single-file `--format=raw`/`--format=
// img` build, or compile pcboot.c on its own and `--link` it (`--format=coff`/`elf`/`aout`).

// Sets the attribute byte (low nibble foreground, high nibble background - bit 7 of the high
// nibble blinks instead of a bright background on most real CGA/EGA/VGA cards) every following
// pcboot_putchar()/pcboot_puts() call writes. The default, before this is ever called, is 0x07
// (light grey on black).
void pcboot_set_attr(unsigned char attr);

// Moves where the next character prints - row 0-24, column 0-79. See this file's own header
// comment: this is bookkeeping only, not the real hardware cursor.
void pcboot_set_cursor(unsigned char row, unsigned char col);

// Writes one character at the current row/column in the current attribute, then advances the
// column (wrapping to the next row at column 80, and back to row 0 after row 24 - see this
// file's own header comment). `c` is written as-is, with no control-character interpretation
// (no `\n`/`\r` handling) - this is a bare character cell write, not a terminal.
void pcboot_putchar(unsigned char c);
// Writes a NUL-terminated string one character at a time via pcboot_putchar().
void pcboot_puts(char *s);

// Fills every one of the 80x25 cells with a space in the current attribute and moves to row 0,
// column 0.
void pcboot_clear_screen();

#endif
