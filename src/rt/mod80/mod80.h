#ifndef RCC_RT_MOD80_H
#define RCC_RT_MOD80_H

// Intel Intellec 8/MOD 80 runtime for rcc's 8080 backend (--target=8080), reaching the system's
// console UART through the 8080's own IN/OUT instructions.
//
// The MOD 80's resident monitor (ROM at $3800-$3FFF) talks to its console over port $00 (data)
// and port $01 (status), the `TTI`/`TTO`/`TTS`/`TTC` port equates in Bill Beech's OCR
// transcription of Intel's own MON-80 V3.0 monitor source
// (retrotechnology.com/restore/mon8_80v30.asm, linked from that project's own
// retrotechnology.com/restore/mon80_proms.html). That source's own console input routine polls
// status bit $01 (`TTYDA`) until it reads *zero*, then reads the data port; its output routine
// polls status bit $04 (`TTYBE`) until it reads zero, then writes the data port - the opposite
// sense from a typical "ready" flag, so this runtime's own busy-waits loop while the bit is set,
// not while it's clear. The same source also complements (`CMA`) every byte on its way in and
// out through the data port, so this runtime's `mod80_putc()`/`mod80_getc()` do the same -
// `mod80_uart_write_data()`/`mod80_uart_read_data()` below move the byte through the port
// completely unchanged, mirroring the hardware register itself.
//
// This runtime covers only the console UART, the one piece of MOD 80 I/O the source above
// documents unambiguously. The same monitor source also equates ports for a PROM-programmer
// module and a paper-tape reader/punch, sharing status port $01 with the console (distinguished
// by other bits), but the OCR transcription's own checksum-verification branch for the tape
// `R`(ead) command reads as inconsistent between its own comment and its own code, so this
// runtime leaves tape I/O out rather than guess at it - see docs/platforms.md's own MOD 80 entry.
//
// A C expression can't name a port directly, so every primitive here stages its one byte through
// a global (`rt_m`) immediately before/after an `asm { in ... }`/`asm { out ... }` block, the
// same reason src/rt/h8/h8.c's own header comment gives for the Heathkit H8.

#define MOD80_UART_DATA 0x00u
#define MOD80_UART_STATUS 0x01u
#define MOD80_UART_RXRDY 0x01u  // TTS/status bit 0 (TTYDA): clear means a byte is waiting
#define MOD80_UART_TXRDY 0x04u  // TTS/status bit 2 (TTYBE): clear means the data port is ready for the next byte out

// --- Low-level port primitives --------------------------------------

// Reads the console status port ($01) and returns it unchanged - bit 0 (MOD80_UART_RXRDY)/bit 2
// (MOD80_UART_TXRDY) are the only two bits this runtime ever checks.
unsigned char mod80_uart_status();
// Writes one byte straight to the console data port ($00), with no wait and no complementing -
// the caller is responsible for both (see mod80_putc()).
void mod80_uart_write_data(unsigned char value);
// Reads one byte straight from the console data port ($00), with no wait and no complementing -
// the caller is responsible for both (see mod80_getc()).
unsigned char mod80_uart_read_data();

// --- Console I/O --------------------------------------------

// Busy-waits while MOD80_UART_TXRDY is set, then writes `c`'s own one's-complement to the
// console data port (the monitor's own `OUT`/`CMA` convention).
void mod80_putc(unsigned char c);
// Writes a NUL-terminated string via mod80_putc(), one character at a time; no newline
// translation - include "\r\n" in `s` for a real terminal to start the next line at column 0.
void mod80_puts(char *s);
// Busy-waits while MOD80_UART_RXRDY is set, then returns the one's-complement of the byte read
// from the console data port (undoing the monitor's own `CMA` convention).
unsigned char mod80_getc();

#endif
