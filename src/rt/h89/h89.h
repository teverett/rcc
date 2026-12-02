#ifndef RCC_RT_H89_H
#define RCC_RT_H89_H

// Heath/Zenith H89 runtime for rcc's Z80 backend (--target=z80), reaching the H89's onboard
// console through its 8250(-compatible) UART at I/O ports $E8-$EF, the same ports the H89's own
// MTR-88/MTR-90 ROM monitor, HDOS and CP/M all use for the console (TT:) device - see
// src/rt/altair/altair.h's own header comment for why every primitive here stages its one byte
// through a global (`rt_a`) immediately before/after an `asm { in ... }`/`asm { out ... }` block.
//
// Only the data register ($E8) and the line status register ($ED) are touched: the UART's baud
// rate (divisor latch at $E8/$E9 with DLAB set in the line control register at $EB) is already
// programmed by the monitor/HDOS/CP/M before a user program ever runs, the same assumption
// src/rt/altair/altair.h makes about the Altair's 88-2SIO board.

#define H89_UART_DATA 0xE8u  // RBR (read)/THR (write), DLAB=0
#define H89_UART_LSR 0xEDu   // line status register
#define H89_LSR_DR 0x01u     // bit 0: receive data ready (a byte is waiting at the data port)
#define H89_LSR_THRE 0x20u   // bit 5: transmitter holding register empty (ready for next byte out)

// --- Low-level port primitives --------------------------------------

// Reads the line status register ($ED) and returns it unchanged - bit 0 (H89_LSR_DR)/bit 5
// (H89_LSR_THRE) are the only two bits this runtime ever checks.
unsigned char h89_uart_status();
// Writes one byte straight to the UART data port ($E8), with no wait - the caller is
// responsible for checking H89_LSR_THRE first (see h89_putc()).
void h89_uart_write_data(unsigned char value);
// Reads one byte straight from the UART data port ($E8), with no wait - the caller is
// responsible for checking H89_LSR_DR first (see h89_getc()).
unsigned char h89_uart_read_data();

// --- Console I/O --------------------------------------------

// Busy-waits on H89_LSR_THRE, then writes `c` to the UART data port.
void h89_putc(unsigned char c);
// Writes a NUL-terminated string via h89_putc(), one character at a time; no newline
// translation - include "\r\n" in `s` for a real terminal to start the next line at column 0.
void h89_puts(char *s);
// Busy-waits on H89_LSR_DR, then returns the byte read from the UART data port.
unsigned char h89_getc();

#endif
