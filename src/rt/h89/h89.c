#include "h89.h"

unsigned char rt_a;

unsigned char h89_uart_status() {
    asm {
        in a, [237]  ; H89_UART_LSR, $ED
        ld [g_rt_a], a
    }
    return rt_a;
}

void h89_uart_write_data(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [232], a  ; H89_UART_DATA, $E8
    }
}

unsigned char h89_uart_read_data() {
    asm {
        in a, [232]  ; H89_UART_DATA, $E8
        ld [g_rt_a], a
    }
    return rt_a;
}

void h89_putc(unsigned char c) {
    while (!(h89_uart_status() & H89_LSR_THRE)) {
    }
    h89_uart_write_data(c);
}

void h89_puts(char *s) {
    while (*s) {
        h89_putc(*s);
        s = s + 1;
    }
}

unsigned char h89_getc() {
    while (!(h89_uart_status() & H89_LSR_DR)) {
    }
    return h89_uart_read_data();
}
