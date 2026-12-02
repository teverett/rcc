#pragma once

// GPIO function-select value that routes a pin through SIO (the fast, single-cycle processor
// I/O block) instead of a dedicated peripheral - see rp2350_gpio_init().
#define RP2350_GPIO_FUNC_SIO 5
// GPIO function-select value that routes a pin to UART0/UART1's TX/RX signal.
#define RP2350_GPIO_FUNC_UART 2

void rp2350_gpio_init(int pin);
void rp2350_gpio_set_dir(int pin, int isOutput);
void rp2350_gpio_put(int pin, int value);
int rp2350_gpio_get(int pin);

// `txPin`/`rxPin` are routed to UART0 (RP2350_GPIO_FUNC_UART) before the UART itself is
// unreset and programmed. `clkHz` is the actual frequency of clk_peri feeding UART0 at the
// time this runs - this library never touches the clock generator (see rp2350.c's own header
// comment), so the caller must know it; it defaults to 12MHz (clk_peri's reset-time source,
// the unconfigured ring oscillator's typical frequency) unless the caller has set up the XOSC/
// PLL and knows the real value.
void rp2350_uart_init(int txPin, int rxPin, unsigned int baud, unsigned int clkHz);
void rp2350_uart_putc(char c);
void rp2350_uart_puts(char *s);
int rp2350_uart_rx_ready();
char rp2350_uart_getc();
