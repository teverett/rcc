#ifndef RCC_RT_ESP8266_H
#define RCC_RT_ESP8266_H

// ESP8266 runtime for rcc's esp8266 backend (--target=esp8266): register-level access to UART0
// (console I/O) and the GPIO controller, the two peripherals whose register layout is reliably,
// publicly documented (Espressif's own register headers and the wider ESP8266 bare-metal
// community, e.g. the NodeMCU/esp-open-sdk `eagle_soc.h` register map). One object, esp8266.lib.
//
// Every function reaches hardware through a fixed memory-mapped address, exactly like
// src/rt/coco/'s own PIA access - no ROM/SDK call of any kind (there is no SDK here at all; see
// this project's own scope decision in docs/known-bugs.md for what's deliberately out of
// scope: Wi-Fi, the NonOS/FreeRTOS SDK, and the boot ROM).
//
// Not covered: anything needing the closed-source Wi-Fi/RF blobs or an RTOS/task scheduler
// (out of scope by design - see docs/known-bugs.md); SPI/I2C/PWM (no simple register-level
// convenience function exists the way UART/GPIO have one - they need bit-banged protocol state
// this header doesn't try to own); the hardware timer peripheral and the `CCOUNT` cycle-counter
// special register (reachable directly from C via `asm { rsr <reg>,ccount }` using this
// backend's own register names - see Esp8266Assembler.h - but not wrapped in a C function here,
// since doing so safely would need an absolute-address store this core's ISA doesn't have the
// way 6502's `sta <label>` does - see docs/known-bugs.md); and IO_MUX pad-function selection
// (GPIO0/GPIO2, the two pins most ESP8266 modules default to breaking out, already default to
// the GPIO function and need no IO_MUX write; every other pin's IO_MUX offset is less
// consistently documented across modules and isn't set here - see docs/known-bugs.md).

// --- UART0: console I/O --------------------------------------------------------------------

#define ESP8266_UART0_BASE 0x60000000u
#define ESP8266_UART_FIFO (ESP8266_UART0_BASE + 0x00u)
#define ESP8266_UART_CLKDIV (ESP8266_UART0_BASE + 0x14u)
#define ESP8266_UART_STATUS (ESP8266_UART0_BASE + 0x1Cu)

// Sets UART0's own baud-rate divider against the APB clock (80MHz - the boot ROM's own default
// UART clock source, never reconfigured here): `UART_CLKDIV = 80000000 / baud`. Doesn't touch
// UART_CONF0 (data bits/parity/stop bits), so whatever left it (ROM boot defaults to 8N1) stays
// in effect.
void esp8266_uart_init(unsigned long baud);
// Blocks while UART0's own TX FIFO is full (its 8-bit counter, UART_STATUS bits 16-22, at or
// past 126 - its real 128-byte depth, left a couple of bytes clear), then writes `c`.
void esp8266_putc(unsigned char c);
// Writes a NUL-terminated string via esp8266_putc(); '\n' is sent as-is (no '\r' is added).
void esp8266_puts(char *s);
// Returns UART0's own RX FIFO byte count (UART_STATUS bits 0-6, 0-128): how many bytes
// esp8266_getc() can read without blocking.
int esp8266_rx_available(void);
// Blocks until UART0's own RX FIFO holds at least one byte, then returns it.
unsigned char esp8266_getc(void);

// --- GPIO -----------------------------------------------------------------------------------

#define ESP8266_GPIO_BASE 0x60000300u
#define ESP8266_GPIO_OUT (ESP8266_GPIO_BASE + 0x00u)
#define ESP8266_GPIO_OUT_SET (ESP8266_GPIO_BASE + 0x04u)
#define ESP8266_GPIO_OUT_CLEAR (ESP8266_GPIO_BASE + 0x08u)
#define ESP8266_GPIO_ENABLE (ESP8266_GPIO_BASE + 0x0Cu)
#define ESP8266_GPIO_ENABLE_SET (ESP8266_GPIO_BASE + 0x10u)
#define ESP8266_GPIO_ENABLE_CLEAR (ESP8266_GPIO_BASE + 0x14u)
#define ESP8266_GPIO_IN (ESP8266_GPIO_BASE + 0x18u)

// Configures GPIO `pin` (0-15) as an output (GPIO_ENABLE_SET, a write-1-to-set register - every
// other pin's own enable bit is left alone). Only GPIO0 and GPIO2 are guaranteed usable without
// an IO_MUX pad-function change this runtime doesn't make - see this header's own comment.
void esp8266_gpio_set_output(int pin);
// Configures GPIO `pin` as an input (GPIO_ENABLE_CLEAR).
void esp8266_gpio_set_input(int pin);
// Drives output pin `pin` high (`value` nonzero, GPIO_OUT_SET) or low (`value` zero,
// GPIO_OUT_CLEAR). Has no effect on a pin still configured as an input.
void esp8266_gpio_write(int pin, int value);
// Returns 0 or 1: the current level GPIO reads back on `pin` (GPIO_IN), input or output.
int esp8266_gpio_read(int pin);

#endif
