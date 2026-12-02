#ifndef RCC_RT_ATARI5200_H
#define RCC_RT_ATARI5200_H

// Atari 5200 runtime library for rcc's 6502 backend (--target=5200), in two objects:
// atari5200.lib (color, sound, controllers, frame timing) and atari5200_text.lib (a 40x24 text
// screen, which calls nothing in atari5200.lib).
//
// The 5200 BIOS has no device drivers for a cartridge to call. Before jumping to the
// cartridge it clears zero page and the GTIA/POKEY/ANTIC registers, installs six RAM vectors
// at $0200-$020B, points ANTIC at its splash-screen display list ($2000, screen memory from
// $3000), enables keypad scanning (SKCTL = 2) and enables the VBLANK and DLI NMIs. It leaves
// POKEY's IRQs disabled (IRQEN and its shadow POKMSK at $00 are 0), so no keypad interrupt is
// ever taken unless a program enables one.
//
// Every frame the BIOS's VBLANK handler increments RTCLOK ($01-$02, low byte at $02) and the
// attract timer ATRACT ($04); unless CRITIC ($03) is nonzero it then copies the shadows
// SDLSTL/SDLSTH/SDMCTL ($05-$07) to ANTIC, the color shadows PCOLR0-3/COLOR0-4 ($08-$10) to
// GTIA's COLPM0-COLBK, POT0-7 to the shadows PADDL0-7 ($11-$18), and restarts the pot scan.
// This library works through those shadows and through registers the handler doesn't touch,
// and never installs an interrupt handler or changes NMIEN, IRQEN or a RAM vector.
//
// The splash display list requests a DLI, and the BIOS's DLI handler then holds the CPU for
// 114 scan lines every frame, rewriting COLPF0 on each and incrementing PCOLR0 ($08). Until
// atari5200_text() replaces that display list, color index 0 (PCOLR0) and the PF0 color don't
// hold the values atari5200_setcolor() gives them.
//
// Anything that needs an interrupt handler of the program's own (display list interrupts,
// POKEY timer IRQs, interrupt-driven keypad input) is outside this library, as are
// player/missile graphics and ANTIC modes other than the mode 2 text screen.

#define ATARI5200_KEY_STAR 10
#define ATARI5200_KEY_HASH 11
#define ATARI5200_KEY_START 12
#define ATARI5200_KEY_PAUSE 13
#define ATARI5200_KEY_RESET 14
#define ATARI5200_KEY_NONE 255

// Sets color `index`: 0-3 player/missile colors (COLPM0-3), 4-7 playfield colors (COLPF0-3),
// 8 the background (COLBK). Writes both the BIOS's shadow, which the VBLANK handler copies to
// GTIA every frame, and the GTIA register itself. Any other index is ignored.
void atari5200_setcolor(unsigned char index, unsigned char value);

// Returns nonzero while controller `stick`'s (0-3) bottom fire button is held (GTIA TRIG0-3).
unsigned char atari5200_trig(unsigned char stick);

// Sets POKEY channel `channel`'s (0-3) frequency divisor (AUDFn) and distortion/volume
// (AUDCn).
void atari5200_sound(unsigned char channel, unsigned char freq, unsigned char distvol);

// Silences all four POKEY channels.
void atari5200_soundoff();

// Restarts POKEY's potentiometer scan now (POTGO). The VBLANK handler already restarts it
// every frame.
void atari5200_potgo();

// Returns potentiometer `pot`'s (0-7; controller n's horizontal axis is 2n, vertical 2n+1)
// value from the last complete scan, as the VBLANK handler copied it to PADDL0-7. The pot
// lines only work while CONSOL bit 2 is set, which atari5200_init() and atari5200_select() do
// and the BIOS doesn't.
unsigned char atari5200_pot(unsigned char pot);

// Silences POKEY (AUDF/AUDC 1-4 and AUDCTL), enables the pot lines and selects controller 0
// for the keypad and top buttons.
void atari5200_init();

// Selects which controller (0-3) atari5200_keypad() and atari5200_topbutton() read, keeping
// the pot lines enabled (CONSOL = 4 | stick). POKEY needs one keyboard scan (about 4 ms; one
// atari5200_waitvbl() is enough) before those two functions report the new controller.
void atari5200_select(unsigned char stick);

// Returns the keypad key currently held on the selected controller: 0-9 for the digits,
// ATARI5200_KEY_STAR/HASH/START/PAUSE/RESET, or ATARI5200_KEY_NONE when no key is held.
// Polls POKEY's KBCODE and SKSTAT directly.
unsigned char atari5200_keypad();

// Returns nonzero while the selected controller's top fire buttons are held (POKEY SKSTAT's
// shift bit).
unsigned char atari5200_topbutton();

// Returns the low byte of the BIOS's frame counter RTCLOK.
unsigned char atari5200_frames();

// Waits until the BIOS's VBLANK handler next runs, so shadow writes made before the call have
// reached the hardware when it returns.
void atari5200_waitvbl();

// Restarts the BIOS's attract-mode timer. After about 9 minutes without a call, the VBLANK
// handler starts cycling every color to protect the screen.
void atari5200_noattract();

// Replaces the BIOS splash screen with a 40x24 ANTIC mode 2 text screen using the BIOS's
// character set ($F800), clears it and homes the cursor. The display list, screen memory and
// cursor live in the top 1K of RAM ($3C00-$3FE1), which the frame stack (growing up from
// $0300) must not reach. Text is COLOR1's ($0D) luminance on COLOR2 ($0E): white on black as
// the BIOS leaves them.
void atari5200_text();

// Clears the text screen and homes the cursor.
void atari5200_cls();

// Moves the cursor to column `x` (0-39), row `y` (0-23). Out-of-range values are ignored.
void atari5200_gotoxy(unsigned char x, unsigned char y);

// Prints `c` at the cursor and advances it, wrapping at column 40 and scrolling the screen up
// at the bottom. A newline (10) moves to the start of the next line. Only ANTIC codes 0-63 are used,
// the uppercase/digit/punctuation half of the character set the BIOS's own splash text uses:
// lowercase letters print as uppercase, and other characters outside ' '-'_' print as a
// space.
void atari5200_putc(char c);

// Prints a NUL-terminated string with atari5200_putc().
void atari5200_puts(char *s);

#endif
