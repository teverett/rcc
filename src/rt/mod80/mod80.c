#include "mod80.h"

unsigned char rt_m;

unsigned char mod80_uart_status() {
    asm {
        in 1  ; MOD80_UART_STATUS ($01)
        sta g_rt_m
    }
    return rt_m;
}

void mod80_uart_write_data(unsigned char value) {
    rt_m = value;
    asm {
        lda g_rt_m
        out 0  ; MOD80_UART_DATA ($00)
    }
}

unsigned char mod80_uart_read_data() {
    asm {
        in 0  ; MOD80_UART_DATA ($00)
        sta g_rt_m
    }
    return rt_m;
}

void mod80_putc(unsigned char c) {
    while (mod80_uart_status() & MOD80_UART_TXRDY) {
    }
    mod80_uart_write_data(~c);
}

void mod80_puts(char *s) {
    while (*s) {
        mod80_putc(*s);
        s = s + 1;
    }
}

unsigned char mod80_getc() {
    while (mod80_uart_status() & MOD80_UART_RXRDY) {
    }
    return ~mod80_uart_read_data();
}
