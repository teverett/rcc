#include "altair.h"

unsigned char rt_a;

unsigned char altair_sio_status() {
    asm {
        in 16  ; ALTAIR_SIO_STATUS ($10)
        sta g_rt_a
    }
    return rt_a;
}

void altair_sio_control(unsigned char value) {
    rt_a = value;
    asm {
        lda g_rt_a
        out 16  ; ALTAIR_SIO_CONTROL ($10)
    }
}

void altair_sio_init(unsigned char mode) {
    altair_sio_control(ALTAIR_SIO_MASTER_RESET);
    altair_sio_control(mode);
}

void altair_sio_write_data(unsigned char value) {
    rt_a = value;
    asm {
        lda g_rt_a
        out 17  ; ALTAIR_SIO_DATA ($11)
    }
}

unsigned char altair_sio_read_data() {
    asm {
        in 17  ; ALTAIR_SIO_DATA ($11)
        sta g_rt_a
    }
    return rt_a;
}

unsigned char altair_sio_errors() {
    return altair_sio_status() & ALTAIR_SIO_ERRORS;
}

unsigned char altair_sio_clear_errors() {
    unsigned char status;
    status = altair_sio_status();
    altair_sio_read_data();
    return status;
}

void altair_putc(unsigned char c) {
    while (!(altair_sio_status() & ALTAIR_SIO_TBMT)) {
    }
    altair_sio_write_data(c);
}

void altair_puts(char *s) {
    while (*s) {
        altair_putc(*s);
        s = s + 1;
    }
}

unsigned char altair_getc() {
    while (!(altair_sio_status() & ALTAIR_SIO_RDA)) {
    }
    return altair_sio_read_data();
}

unsigned char altair_kbhit() {
    return altair_sio_status() & ALTAIR_SIO_RDA;
}

unsigned char altair_sio_b_status() {
    asm {
        in 18  ; ALTAIR_SIO_B_STATUS ($12)
        sta g_rt_a
    }
    return rt_a;
}

void altair_sio_b_control(unsigned char value) {
    rt_a = value;
    asm {
        lda g_rt_a
        out 18  ; ALTAIR_SIO_B_CONTROL ($12)
    }
}

void altair_sio_b_init(unsigned char mode) {
    altair_sio_b_control(ALTAIR_SIO_MASTER_RESET);
    altair_sio_b_control(mode);
}

void altair_sio_b_write_data(unsigned char value) {
    rt_a = value;
    asm {
        lda g_rt_a
        out 19  ; ALTAIR_SIO_B_DATA ($13)
    }
}

unsigned char altair_sio_b_read_data() {
    asm {
        in 19  ; ALTAIR_SIO_B_DATA ($13)
        sta g_rt_a
    }
    return rt_a;
}

unsigned char altair_sio_b_errors() {
    return altair_sio_b_status() & ALTAIR_SIO_ERRORS;
}

unsigned char altair_sio_b_clear_errors() {
    unsigned char status;
    status = altair_sio_b_status();
    altair_sio_b_read_data();
    return status;
}

void altair_sio_b_putc(unsigned char c) {
    while (!(altair_sio_b_status() & ALTAIR_SIO_TBMT)) {
    }
    altair_sio_b_write_data(c);
}

void altair_sio_b_puts(char *s) {
    while (*s) {
        altair_sio_b_putc(*s);
        s = s + 1;
    }
}

unsigned char altair_sio_b_getc() {
    while (!(altair_sio_b_status() & ALTAIR_SIO_RDA)) {
    }
    return altair_sio_b_read_data();
}

unsigned char altair_sio_b_kbhit() {
    return altair_sio_b_status() & ALTAIR_SIO_RDA;
}

unsigned char altair_sense_switches() {
    asm {
        in 255  ; ALTAIR_SENSE_SWITCHES ($FF)
        sta g_rt_a
    }
    return rt_a;
}
