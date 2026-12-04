#ifndef RCC_RT_SUN2_H
#define RCC_RT_SUN2_H

// Console I/O for `--target=68010-sun2`, through the PROM monitor's `sunromvec` jump table
// instead of the Zilog 8530 SCC directly: the monitor leaves every device (including the
// console serial port) mapped and initialized before a loaded program ever gets control (Sun-2
// Firmware Design Document section 4.2, "Host System Initialization"), and the vector table at
// address 0 - referenced directly by hardware as the 68010's own reset SSP/PC, so it can never
// move - gives every loaded program the same call-through-a-fixed-address access the monitor
// itself uses (`*romp->v_putchar`, per that document's chapter 10, "Sunromvec Layout").
//
// Field offsets below are this header's own index*4 count through that chapter's field list
// (v_initsp=0, v_startmon=1, v_diagberr=2, v_bootparam=3, v_memorysize=4, v_getchar=5,
// v_putchar=6, v_mayget=7, v_mayput=8, ...), taken from an OCR'd scan of the document, not a
// real `sunromvec.h` or hardware - unverified until checked against one (see
// docs/known-bugs.md's Sun-2 emulator entry, which blocks that check for now).
//
// The calling convention assumed here - argument pushed on the stack, result in D0, caller
// cleans up after the call - is this library's own best guess at how the monitor's C-compiled
// routines expect to be called; it is not stated in the document and is likewise unverified.
//
// Two different field shapes appear in that chapter's list, both confirmed from its own text
// rather than guessed: a comment of the form "Address of X" (v_fbaddr, v_font, and elsewhere
// v_keybzscc - "Address of keyboard in use") means the field's own stored value already is
// that address, no further dereference needed. A comment describing a value or flag itself
// (v_fbthere "Is frame buffer physically there?", v_screen_x/v_screen_y "value of current
// X/Y position") means the field is a pointer *to* where the monitor keeps that value, and
// needs exactly one dereference - confirmed directly for the sibling field v_memorysize, whose
// own description says the total physical memory in bytes "will be stored in *romp->
// v_memorysize", not in v_memorysize itself.

// Blocks until a character is available from the current input source, then returns it.
int sun2_getc(void);
// Returns the next character already waiting on the current input source, or -1 if none is.
int sun2_maygetc(void);
// Writes `c` to the current output sink. Blocks if the sink isn't ready.
void sun2_putc(int c);
// Writes `c` to the current output sink if it's ready; returns 0 on success, -1 otherwise.
int sun2_mayputc(int c);

// Nonzero if a framebuffer is physically present.
int sun2_fb_present(void);
// The framebuffer's base address, word-addressed per the Sun-2 Architecture Manual (bit 15 of
// word 0 is the top-left pixel; consecutive words run along each scan line).
unsigned int sun2_fb_addr(void);
// The monitor's own idea of the cursor's current column/row on the framebuffer text terminal.
int sun2_cursor_x(void);
int sun2_cursor_y(void);
// Writes `c` to the framebuffer text terminal directly, regardless of the current output sink.
void sun2_fwritechar(int c);
// Writes the NUL-terminated string `s` to the framebuffer text terminal directly - the
// monitor's own faster alternative to calling sun2_fwritechar() in a loop.
void sun2_fwritestr(const char *s);

// The Multibus (Machine Type 1) implementation's monochrome bitmap: 1152x900, 1 bit per pixel,
// MSB-first within each byte (Sun-2 Architecture Manual section 6.2/8.9).
#define SUN2_FB_WIDTH 1152
#define SUN2_FB_HEIGHT 900

// Sets/clears pixel (x, y) in the framebuffer. Neither checks sun2_fb_present() first, nor
// clips x/y to SUN2_FB_WIDTH/SUN2_FB_HEIGHT - the caller's job, same as every other direct
// hardware access in this project's runtime libraries.
void sun2_set_pixel(int x, int y);
void sun2_clear_pixel(int x, int y);
// Zeroes the whole 128KByte framebuffer block (the Architecture Manual's own stated size for
// it, section 6.2 - slightly more than SUN2_FB_WIDTH/8*SUN2_FB_HEIGHT bytes of real pixels).
void sun2_fb_clear(void);

// Keyboard input through sunromvec's v_getkey/v_initgetkey, the same calling convention as
// every other callable field here. Must call sun2_initkey() once before the first
// sun2_getkey() call (its own comment: "Initialize before first get key"). v_getkey's own
// comment, "Get next translated key if one exists", reads as non-blocking, but the Firmware
// Design Document never states what value means "none ready" - unconfirmed, left for the
// caller to discover (see docs/known-bugs.md).
void sun2_initkey(void);
int sun2_getkey(void);
// The monitor's own up/down keyboard translation-table selector and keyboard-type ID byte.
int sun2_keyboard_translation(void);
int sun2_keyboard_id(void);

// No mouse input is implemented. The Firmware Design Document's own `sunromvec` chapter (read
// in full while writing this library) has no mouse-specific field anywhere in it; the
// Architecture Manual's "Keyboard/Mouse UART" section describes the keyboard and mouse as
// sharing one Zilog 8530 SCC channel, so mouse reports are presumably interleaved into the
// same serial stream v_getkey/v_keybuf read, using a protocol this library found no
// documentation for - see docs/known-bugs.md.

#endif
