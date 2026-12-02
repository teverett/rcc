#include "h8.h"

unsigned char rt_h;

unsigned char h8_uart_status() {
    asm {
        in 237  ; H8_UART_LSR ($ED)
        sta g_rt_h
    }
    return rt_h;
}

void h8_uart_write_data(unsigned char value) {
    rt_h = value;
    asm {
        lda g_rt_h
        out 232  ; H8_UART_DATA ($E8)
    }
}

unsigned char h8_uart_read_data() {
    asm {
        in 232  ; H8_UART_DATA ($E8)
        sta g_rt_h
    }
    return rt_h;
}

void h8_putc(unsigned char c) {
    while (!(h8_uart_status() & H8_UART_THRE)) {
    }
    h8_uart_write_data(c);
}

void h8_puts(char *s) {
    while (*s) {
        h8_putc(*s);
        s = s + 1;
    }
}

unsigned char h8_getc() {
    while (!(h8_uart_status() & H8_UART_DR)) {
    }
    return h8_uart_read_data();
}
