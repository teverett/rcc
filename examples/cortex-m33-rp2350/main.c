#include "../../src/rt/rp2350/rp2350.h"

// GPIO25 is the Raspberry Pi Pico 2's own user LED; GPIO0/GPIO1 are its default UART0 TX/RX.
#define LED_PIN 25
#define UART_TX_PIN 0
#define UART_RX_PIN 1
// The ring oscillator's typical frequency right after reset, before any clock configuration -
// see rp2350.h's own comment on rp2350_uart_init()'s `clkHz` parameter.
#define CLK_HZ 12000000

int main() {
    rp2350_gpio_init(LED_PIN);
    rp2350_gpio_set_dir(LED_PIN, 1);
    rp2350_gpio_put(LED_PIN, 1);

    rp2350_uart_init(UART_TX_PIN, UART_RX_PIN, 9600, CLK_HZ);
    rp2350_uart_puts("HELLO, WORLD!\r\n");

    return 0;
}
