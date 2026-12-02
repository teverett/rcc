#ifndef RCC_RT_IMSAI_H
#define RCC_RT_IMSAI_H

// IMSAI 8080 runtime for rcc's 8080 backend (--target=8080), reaching the IMSAI SIO-2 serial
// board and the front panel through the 8080's own IN/OUT instructions.
//
// The IMSAI 8080 is an S-100 machine like the Altair 8800 (see src/rt/altair/altair.h): beyond
// its own SIO-2 board and front panel, every board is an optional add-in with no single fixed
// address, so this runtime covers only those two.
//
// - SIO-2 (IMSAI SIO 2-2 manual): two Intel 8251 USARTs in a block of 16 ports whose upper
//   four address bits are jumpered; this runtime assumes base address $00, the one the manual
//   calls normal and the z80pack/IMSAI8080esp emulators use. A0 selects control (1) or data (0),
//   A1 selects channel A, A2 channel B and A3 the board's own control port, giving channel A
//   data $02 / control-status $03, channel B data $04 / control-status $05 and the board
//   control port $08. The baud rate is jumper-selected on the board, which clocks each 8251 at
//   16 times that rate, so asynchronous modes must use the x16 baud-rate factor.
// - Front panel (IMSAI CP-A): `IN $FF` reads the eight programmed-input sense switches (the
//   upper address switches A8-A15) and `OUT $FF` drives the eight programmed-output LEDs, whose
//   data is inverted in hardware (a 0 bit lights its LED).
//
// A C expression can't name a port directly, so every primitive here stages its one byte
// through a global (`rt_i`) immediately before/after an `asm { in ... }`/`asm { out ... }`
// block.

#define IMSAI_SIO_DATA 0x02u
#define IMSAI_SIO_STATUS 0x03u   // channel A status (read)
#define IMSAI_SIO_CONTROL 0x03u  // channel A mode/command (write)
#define IMSAI_SIO_B_DATA 0x04u
#define IMSAI_SIO_B_STATUS 0x05u
#define IMSAI_SIO_B_CONTROL 0x05u
#define IMSAI_SIO_BOARD 0x08u
#define IMSAI_FRONT_PANEL 0xFFu

// 8251 status register bits.
#define IMSAI_SIO_TXRDY 0x01u    // the data port is ready for the next byte out
#define IMSAI_SIO_RXRDY 0x02u    // a byte is waiting at the data port
#define IMSAI_SIO_TXEMPTY 0x04u  // the transmitter has shifted out its last byte
#define IMSAI_SIO_PE 0x08u       // parity error
#define IMSAI_SIO_OE 0x10u       // overrun error
#define IMSAI_SIO_FE 0x20u       // framing error
#define IMSAI_SIO_BRKDET 0x40u   // break detected (SYNDET in synchronous mode)
#define IMSAI_SIO_DSR 0x80u      // the DSR input is asserted
#define IMSAI_SIO_ERRORS 0x38u

// 8251 asynchronous mode byte fields; a mode byte is one value from each group OR'd together.
#define IMSAI_SIO_X1 0x01u
#define IMSAI_SIO_X16 0x02u
#define IMSAI_SIO_X64 0x03u
#define IMSAI_SIO_BITS5 0x00u
#define IMSAI_SIO_BITS6 0x04u
#define IMSAI_SIO_BITS7 0x08u
#define IMSAI_SIO_BITS8 0x0Cu
#define IMSAI_SIO_PARITY_NONE 0x00u
#define IMSAI_SIO_PARITY_ODD 0x10u
#define IMSAI_SIO_PARITY_EVEN 0x30u
#define IMSAI_SIO_STOP1 0x40u
#define IMSAI_SIO_STOP1_5 0x80u
#define IMSAI_SIO_STOP2 0xC0u
// x16, 7 data bits, no parity, 2 stop bits: the mode byte in the SIO 2-2 manual's own sample.
#define IMSAI_SIO_MODE_DEFAULT 0xCAu

// 8251 command byte bits.
#define IMSAI_SIO_TXEN 0x01u
#define IMSAI_SIO_DTR 0x02u
#define IMSAI_SIO_RXEN 0x04u
#define IMSAI_SIO_SBRK 0x08u   // hold the transmit line at a break level
#define IMSAI_SIO_ER 0x10u     // clear PE/OE/FE
#define IMSAI_SIO_RTS 0x20u
#define IMSAI_SIO_IR 0x40u     // internal reset: the next control byte is a mode byte
#define IMSAI_SIO_EH 0x80u     // synchronous hunt mode
// Transmitter and receiver enabled, DTR and RTS asserted: the SIO 2-2 manual's sample command.
#define IMSAI_SIO_COMMAND_DEFAULT 0x27u

// SIO-2 board control port ($08). Written: per-channel interrupt enable and carrier-detect
// output. Read: carrier-detect and CTS inputs; the other four bits read as 1.
#define IMSAI_SIO_BOARD_INT_A 0x01u
#define IMSAI_SIO_BOARD_CD_OUT_A 0x02u
#define IMSAI_SIO_BOARD_INT_B 0x10u
#define IMSAI_SIO_BOARD_CD_OUT_B 0x20u
#define IMSAI_SIO_BOARD_CD_A 0x04u
#define IMSAI_SIO_BOARD_CTS_A 0x08u
#define IMSAI_SIO_BOARD_CD_B 0x40u
#define IMSAI_SIO_BOARD_CTS_B 0x80u

// --- Channel A (console) primitives ---------------------------------

unsigned char imsai_sio_status();
// Writes `value` to the 8251's control port ($03) unchanged: a mode byte straight after a
// reset, a command byte otherwise.
void imsai_sio_control(unsigned char value);
// Writes `value` as a command byte and remembers it for imsai_sio_clear_errors().
void imsai_sio_command(unsigned char value);
// Puts the 8251 back into its expecting-a-mode-byte state from any state: three 0 bytes
// (absorbing a pending mode byte and up to two sync characters) and then IMSAI_SIO_IR.
void imsai_sio_reset();
// imsai_sio_reset(), then writes `mode` and `command`.
void imsai_sio_init(unsigned char mode, unsigned char command);
// Writes one byte straight to the data port ($02), with no wait.
void imsai_sio_write_data(unsigned char value);
// Reads one byte straight from the data port ($02), with no wait.
unsigned char imsai_sio_read_data();
// Returns the PE/OE/FE bits of the status register.
unsigned char imsai_sio_errors();
// Rewrites the last command byte with IMSAI_SIO_ER set, clearing PE/OE/FE.
void imsai_sio_clear_errors();

// --- Channel A console I/O ------------------------------------------

// Busy-waits on IMSAI_SIO_TXRDY, then writes `c` to the data port.
void imsai_putc(unsigned char c);
// Writes a NUL-terminated string via imsai_putc(), with no newline translation.
void imsai_puts(char *s);
// Busy-waits on IMSAI_SIO_RXRDY, then returns the byte read from the data port.
unsigned char imsai_getc();
// Returns nonzero when a byte is waiting at the data port.
unsigned char imsai_kbhit();

// --- Channel B primitives and I/O ($04/$05) -------------------------

unsigned char imsai_sio_b_status();
void imsai_sio_b_control(unsigned char value);
void imsai_sio_b_command(unsigned char value);
void imsai_sio_b_reset();
void imsai_sio_b_init(unsigned char mode, unsigned char command);
void imsai_sio_b_write_data(unsigned char value);
unsigned char imsai_sio_b_read_data();
unsigned char imsai_sio_b_errors();
void imsai_sio_b_clear_errors();
void imsai_sio_b_putc(unsigned char c);
void imsai_sio_b_puts(char *s);
unsigned char imsai_sio_b_getc();
unsigned char imsai_sio_b_kbhit();

// --- SIO-2 board control port ($08) ---------------------------------

unsigned char imsai_sio_board_status();
void imsai_sio_board_control(unsigned char value);

// --- Front panel ($FF) ----------------------------------------------

// Returns the programmed-input sense switches A8-A15 (bit 0 = A8).
unsigned char imsai_sense_switches();
// Shows `pattern` on the programmed-output LEDs, a 1 bit lighting its LED.
void imsai_set_lights(unsigned char pattern);

#endif
