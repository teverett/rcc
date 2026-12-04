#include "esp8266.h"

void esp8266_uart_init(unsigned long baud) {
    unsigned long *clkdiv;
    clkdiv = (unsigned long *)ESP8266_UART_CLKDIV;
    *clkdiv = 80000000 / baud;
}

void esp8266_putc(unsigned char c) {
    unsigned long *status;
    unsigned char *fifo;
    unsigned long count;
    status = (unsigned long *)ESP8266_UART_STATUS;
    fifo = (unsigned char *)ESP8266_UART_FIFO;
    while (1) {
        count = (*status >> 16) & 0xFF;
        if (count < 126) break;
    }
    *fifo = c;
}

void esp8266_puts(char *s) {
    while (*s) {
        esp8266_putc(*s);
        s = s + 1;
    }
}

int esp8266_rx_available(void) {
    unsigned long *status;
    unsigned long count;
    status = (unsigned long *)ESP8266_UART_STATUS;
    count = *status & 0xFF;
    return count;
}

unsigned char esp8266_getc(void) {
    unsigned char *fifo;
    fifo = (unsigned char *)ESP8266_UART_FIFO;
    while (esp8266_rx_available() == 0) {
    }
    return *fifo;
}

void esp8266_gpio_set_output(int pin) {
    unsigned long *enableSet;
    unsigned long mask;
    mask = 1;
    enableSet = (unsigned long *)ESP8266_GPIO_ENABLE_SET;
    *enableSet = mask << pin;
}

void esp8266_gpio_set_input(int pin) {
    unsigned long *enableClear;
    unsigned long mask;
    mask = 1;
    enableClear = (unsigned long *)ESP8266_GPIO_ENABLE_CLEAR;
    *enableClear = mask << pin;
}

void esp8266_gpio_write(int pin, int value) {
    unsigned long *reg;
    unsigned long mask;
    mask = 1;
    if (value) {
        reg = (unsigned long *)ESP8266_GPIO_OUT_SET;
    } else {
        reg = (unsigned long *)ESP8266_GPIO_OUT_CLEAR;
    }
    *reg = mask << pin;
}

int esp8266_gpio_read(int pin) {
    unsigned long *in;
    unsigned long bit;
    in = (unsigned long *)ESP8266_GPIO_IN;
    bit = (*in >> pin) & 1;
    return bit;
}
