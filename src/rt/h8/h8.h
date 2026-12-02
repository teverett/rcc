#ifndef RCC_RT_H8_H
#define RCC_RT_H8_H

// Heathkit H8 runtime for rcc's 8080 backend (--target=8080), reaching the H8-4 serial card's
// console UART through the 8080's own IN/OUT instructions (see I8080Assembler.h's own header
// comment for why those needed adding to this backend's in-process assembler at all).
//
// The H8's own proprietary 50-pin bus has no S-100-style free-for-all - the H8-4 serial card's
// four 8250-compatible UARTs are the machine's one standard way to reach a terminal, and the
// SEBHC Heath8080A project's own H8 emulator (sebhc.github.io/sebhc/project8080/) places the
// console UART's register block at the fixed base $E8 (octal 350), the convention this runtime
// follows since Heath's own H8-5/H8-4 card manuals exist only as unreadable scanned images.
// Register offsets from that base match the 8250's own fixed layout: offset 0 is the data
// register (THR on write, RBR on read), offset 5 is the line status register (LSR) - this
// runtime only ever reads bit 0 (data ready) and bit 5 (transmit holding register empty) of it.
//
// A C expression can't name a port directly, so every primitive here stages its one byte
// through a global (`rt_h`) immediately before/after an `asm { in ... }`/`asm { out ... }`
// block, the same reason src/rt/altair/altair.c's own header comment gives for the Altair's
// 2SIO.
//
// This runtime covers only the console UART. The H8's own front-panel display/switches and the
// H8-5 cassette interface are also standard H8 hardware, but the only sources this project found
// for their register layout (the SEBHC project8080 pages above) give only isolated facts - one
// front-panel control bit, one pair of cassette port numbers - not a documented register map
// complete enough to implement reliably without inventing behavior Heath itself never published
// in a readable form. Heath's own H8-5 card manual (the primary source) survives only as an
// unreadable scanned image. See docs/platforms.md's own H8 entry.



#define H8_UART_DATA 0xE8u
#define H8_UART_LSR 0xEDu
#define H8_UART_DR 0x01u     // LSR bit 0: a byte is waiting at the data register
#define H8_UART_THRE 0x20u   // LSR bit 5: the data register is ready for the next byte out

// --- Low-level port primitives --------------------------------------

// Reads the console UART's LSR ($ED) and returns it unchanged - bit 0 (H8_UART_DR)/bit 5
// (H8_UART_THRE) are the only two bits this runtime ever checks.
unsigned char h8_uart_status();
// Writes one byte straight to the console UART's data register ($E8), with no wait - the caller
// is responsible for checking H8_UART_THRE first (see h8_putc()).
void h8_uart_write_data(unsigned char value);
// Reads one byte straight from the console UART's data register ($E8), with no wait - the caller
// is responsible for checking H8_UART_DR first (see h8_getc()).
unsigned char h8_uart_read_data();

// --- Console I/O --------------------------------------------

// Busy-waits on H8_UART_THRE, then writes `c` to the console UART's data register.
void h8_putc(unsigned char c);
// Writes a NUL-terminated string via h8_putc(), one character at a time; no newline
// translation - include "\r\n" in `s` for a real terminal to start the next line at column 0.
void h8_puts(char *s);
// Busy-waits on H8_UART_DR, then returns the byte read from the console UART's data register.
unsigned char h8_getc();

#endif
