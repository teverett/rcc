#include "imsai.h"

unsigned char rt_i;
unsigned char rt_i_command_a;
unsigned char rt_i_command_b;

unsigned char imsai_sio_status() {
    asm {
        in 3  ; IMSAI_SIO_STATUS ($03)
        sta g_rt_i
    }
    return rt_i;
}

void imsai_sio_control(unsigned char value) {
    rt_i = value;
    asm {
        lda g_rt_i
        out 3  ; IMSAI_SIO_CONTROL ($03)
    }
}

void imsai_sio_command(unsigned char value) {
    rt_i_command_a = value;
    imsai_sio_control(value);
}

void imsai_sio_reset() {
    imsai_sio_control(0);
    imsai_sio_control(0);
    imsai_sio_control(0);
    imsai_sio_control(IMSAI_SIO_IR);
}

void imsai_sio_init(unsigned char mode, unsigned char command) {
    imsai_sio_reset();
    imsai_sio_control(mode);
    imsai_sio_command(command);
}

void imsai_sio_write_data(unsigned char value) {
    rt_i = value;
    asm {
        lda g_rt_i
        out 2  ; IMSAI_SIO_DATA ($02)
    }
}

unsigned char imsai_sio_read_data() {
    asm {
        in 2  ; IMSAI_SIO_DATA ($02)
        sta g_rt_i
    }
    return rt_i;
}

unsigned char imsai_sio_errors() {
    return imsai_sio_status() & IMSAI_SIO_ERRORS;
}

void imsai_sio_clear_errors() {
    imsai_sio_control(rt_i_command_a | IMSAI_SIO_ER);
}

void imsai_putc(unsigned char c) {
    while (!(imsai_sio_status() & IMSAI_SIO_TXRDY)) {
    }
    imsai_sio_write_data(c);
}

void imsai_puts(char *s) {
    while (*s) {
        imsai_putc(*s);
        s = s + 1;
    }
}

unsigned char imsai_getc() {
    while (!(imsai_sio_status() & IMSAI_SIO_RXRDY)) {
    }
    return imsai_sio_read_data();
}

unsigned char imsai_kbhit() {
    return imsai_sio_status() & IMSAI_SIO_RXRDY;
}

unsigned char imsai_sio_b_status() {
    asm {
        in 5  ; IMSAI_SIO_B_STATUS ($05)
        sta g_rt_i
    }
    return rt_i;
}

void imsai_sio_b_control(unsigned char value) {
    rt_i = value;
    asm {
        lda g_rt_i
        out 5  ; IMSAI_SIO_B_CONTROL ($05)
    }
}

void imsai_sio_b_command(unsigned char value) {
    rt_i_command_b = value;
    imsai_sio_b_control(value);
}

void imsai_sio_b_reset() {
    imsai_sio_b_control(0);
    imsai_sio_b_control(0);
    imsai_sio_b_control(0);
    imsai_sio_b_control(IMSAI_SIO_IR);
}

void imsai_sio_b_init(unsigned char mode, unsigned char command) {
    imsai_sio_b_reset();
    imsai_sio_b_control(mode);
    imsai_sio_b_command(command);
}

void imsai_sio_b_write_data(unsigned char value) {
    rt_i = value;
    asm {
        lda g_rt_i
        out 4  ; IMSAI_SIO_B_DATA ($04)
    }
}

unsigned char imsai_sio_b_read_data() {
    asm {
        in 4  ; IMSAI_SIO_B_DATA ($04)
        sta g_rt_i
    }
    return rt_i;
}

unsigned char imsai_sio_b_errors() {
    return imsai_sio_b_status() & IMSAI_SIO_ERRORS;
}

void imsai_sio_b_clear_errors() {
    imsai_sio_b_control(rt_i_command_b | IMSAI_SIO_ER);
}

void imsai_sio_b_putc(unsigned char c) {
    while (!(imsai_sio_b_status() & IMSAI_SIO_TXRDY)) {
    }
    imsai_sio_b_write_data(c);
}

void imsai_sio_b_puts(char *s) {
    while (*s) {
        imsai_sio_b_putc(*s);
        s = s + 1;
    }
}

unsigned char imsai_sio_b_getc() {
    while (!(imsai_sio_b_status() & IMSAI_SIO_RXRDY)) {
    }
    return imsai_sio_b_read_data();
}

unsigned char imsai_sio_b_kbhit() {
    return imsai_sio_b_status() & IMSAI_SIO_RXRDY;
}

unsigned char imsai_sio_board_status() {
    asm {
        in 8  ; IMSAI_SIO_BOARD ($08)
        sta g_rt_i
    }
    return rt_i;
}

void imsai_sio_board_control(unsigned char value) {
    rt_i = value;
    asm {
        lda g_rt_i
        out 8  ; IMSAI_SIO_BOARD ($08)
    }
}

unsigned char imsai_sense_switches() {
    asm {
        in 255  ; IMSAI_FRONT_PANEL ($FF)
        sta g_rt_i
    }
    return rt_i;
}

void imsai_set_lights(unsigned char pattern) {
    rt_i = ~pattern;
    asm {
        lda g_rt_i
        out 255  ; IMSAI_FRONT_PANEL ($FF)
    }
}
