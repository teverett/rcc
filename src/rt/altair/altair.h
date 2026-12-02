#ifndef RCC_RT_ALTAIR_H
#define RCC_RT_ALTAIR_H

// MITS Altair 8800 runtime for rcc's 8080 backend (--target=8080), reaching the 88-2SIO serial
// board and the front panel through the 8080's own IN/OUT instructions (see I8080Assembler.h's
// own header comment for why those needed adding to this backend's in-process assembler at all).
//
// The Altair's bus is S-100: beyond the 2SIO almost every board (disk controller, memory-mapped
// video) is an optional add-in with no single fixed address across real machines, so this
// runtime stays to the conventions nearly every surviving Altair setup used:
//
// - The 88-2SIO at base address $10 (octal 020), the address MITS's own software, Altair BASIC
//   and CP/M's BIOS assume. The board carries two MC6850 ACIAs ("ports"): port A (the console)
//   at control/status $10 and data $11, port B at control/status $12 and data $13. Each port's
//   control register is write-only and its status register read-only, both at the same address.
//   The baud rate itself is jumper-selected on the board; software picks only the ACIA's clock
//   divide (divide-by-1, -16 or -64), word format and interrupt enables.
// - The front panel's sense switches (A8-A15), read with `IN $FF` (octal 377) - part of the
//   Altair 8800's own front panel, and the reason the 2SIO manual reserves address 255.
//
// A C expression can't name a port directly, so every primitive here stages its one byte
// through a global (`rt_a`) immediately before/after an `asm { in ... }`/`asm { out ... }`
// block.

#define ALTAIR_SIO_STATUS 0x10u   // port A status (read)
#define ALTAIR_SIO_CONTROL 0x10u  // port A control (write)
#define ALTAIR_SIO_DATA 0x11u
#define ALTAIR_SIO_B_STATUS 0x12u
#define ALTAIR_SIO_B_CONTROL 0x12u
#define ALTAIR_SIO_B_DATA 0x13u
#define ALTAIR_SENSE_SWITCHES 0xFFu

// MC6850 status register bits.
#define ALTAIR_SIO_RDA 0x01u   // RDRF: a byte is waiting at the data port
#define ALTAIR_SIO_TBMT 0x02u  // TDRE: the data port is ready for the next byte out
#define ALTAIR_SIO_DCD 0x04u   // carrier lost; latched until status then data are read
#define ALTAIR_SIO_CTS 0x08u   // Clear-to-Send input is high (not clear to send)
#define ALTAIR_SIO_FE 0x10u    // framing error on the byte in the data register
#define ALTAIR_SIO_OVRN 0x20u  // receiver overrun: bytes were lost before this one was read
#define ALTAIR_SIO_PE 0x40u    // parity error on the byte in the data register
#define ALTAIR_SIO_IRQ 0x80u   // the ACIA is asserting its interrupt request
#define ALTAIR_SIO_ERRORS 0x70u

// MC6850 control register fields; a mode byte is one value from each group OR'd together.
#define ALTAIR_SIO_DIV1 0x00u
#define ALTAIR_SIO_DIV16 0x01u
#define ALTAIR_SIO_DIV64 0x02u
#define ALTAIR_SIO_MASTER_RESET 0x03u
#define ALTAIR_SIO_7E2 0x00u
#define ALTAIR_SIO_7O2 0x04u
#define ALTAIR_SIO_7E1 0x08u
#define ALTAIR_SIO_7O1 0x0Cu
#define ALTAIR_SIO_8N2 0x10u
#define ALTAIR_SIO_8N1 0x14u
#define ALTAIR_SIO_8E1 0x18u
#define ALTAIR_SIO_8O1 0x1Cu
#define ALTAIR_SIO_RTS_LOW 0x00u        // RTS low, transmit interrupt disabled
#define ALTAIR_SIO_TX_INT 0x20u         // RTS low, transmit interrupt enabled
#define ALTAIR_SIO_RTS_HIGH 0x40u       // RTS high, transmit interrupt disabled
#define ALTAIR_SIO_TX_BREAK 0x60u       // RTS low, send a break level, transmit interrupt disabled
#define ALTAIR_SIO_RX_INT 0x80u
// Divide-by-16, 8 data bits, no parity, 2 stop bits, interrupts off: octal 021, the mode MITS's own 2SIO
// bootstrap loader writes.
#define ALTAIR_SIO_MODE_DEFAULT 0x11u

// --- Port A (console) primitives ------------------------------------

unsigned char altair_sio_status();
// Writes `value` to the control register ($10) unchanged.
void altair_sio_control(unsigned char value);
// Master-resets the ACIA, then writes `mode` to the control register.
void altair_sio_init(unsigned char mode);
// Writes one byte straight to the data port ($11), with no wait.
void altair_sio_write_data(unsigned char value);
// Reads one byte straight from the data port ($11), with no wait.
unsigned char altair_sio_read_data();
// Returns the FE/OVRN/PE bits of the status register.
unsigned char altair_sio_errors();
// Reads status, then data, which clears FE/OVRN/PE and a latched DCD; returns the status read.
unsigned char altair_sio_clear_errors();

// --- Port A console I/O ---------------------------------------------

// Busy-waits on ALTAIR_SIO_TBMT, then writes `c` to the data port.
void altair_putc(unsigned char c);
// Writes a NUL-terminated string via altair_putc(), with no newline translation.
void altair_puts(char *s);
// Busy-waits on ALTAIR_SIO_RDA, then returns the byte read from the data port.
unsigned char altair_getc();
// Returns nonzero when a byte is waiting at the data port.
unsigned char altair_kbhit();

// --- Port B primitives and I/O --------------------------------------

unsigned char altair_sio_b_status();
void altair_sio_b_control(unsigned char value);
void altair_sio_b_init(unsigned char mode);
void altair_sio_b_write_data(unsigned char value);
unsigned char altair_sio_b_read_data();
unsigned char altair_sio_b_errors();
unsigned char altair_sio_b_clear_errors();
void altair_sio_b_putc(unsigned char c);
void altair_sio_b_puts(char *s);
unsigned char altair_sio_b_getc();
unsigned char altair_sio_b_kbhit();

// --- Front panel ----------------------------------------------------

// Returns the sense switches A8-A15 (bit 0 = A8), read from port $FF.
unsigned char altair_sense_switches();

#endif
