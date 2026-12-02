#include "kaypro.h"

unsigned char rt_a;
unsigned char rt_e;
unsigned int rt_de;
unsigned int rt_hl;

char kaypro_getc() {
    asm {
        ld c, 1
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void kaypro_putc(char c) {
    rt_e = c;
    asm {
        ld c, 2
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

void kaypro_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        kaypro_putc(s[i]);
        i = i + 1;
    }
}

void kaypro_print(char *s) {
    rt_de = (unsigned int)s;
    asm {
        ld c, 9
        ld de, [g_rt_de]
        call 5
    }
}

unsigned char kaypro_direct_io(unsigned char c) {
    rt_e = c;
    asm {
        ld c, 6
        ld hl, g_rt_e
        ld e, m
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_get_iobyte() {
    asm {
        ld c, 7
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void kaypro_set_iobyte(unsigned char b) {
    rt_e = b;
    asm {
        ld c, 8
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

char kaypro_reader_in() {
    asm {
        ld c, 3
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void kaypro_punch_out(char c) {
    rt_e = c;
    asm {
        ld c, 4
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

void kaypro_list_out(char c) {
    rt_e = c;
    asm {
        ld c, 5
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

void kaypro_read_line(unsigned char *buf) {
    rt_de = (unsigned int)buf;
    asm {
        ld c, 10
        ld de, [g_rt_de]
        call 5
    }
}

unsigned char kaypro_const() {
    asm {
        ld c, 11
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void kaypro_warm_boot() {
    asm {
        ld c, 0
        call 5
    }
}

unsigned int kaypro_version() {
    asm {
        ld c, 12
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

void kaypro_reset_disk() {
    asm {
        ld c, 13
        call 5
    }
}

void kaypro_select_disk(unsigned char drive) {
    rt_e = drive;
    asm {
        ld c, 14
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

unsigned char kaypro_get_disk() {
    asm {
        ld c, 25
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned int kaypro_get_login_vector() {
    asm {
        ld c, 24
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

unsigned int kaypro_get_alloc_addr() {
    asm {
        ld c, 27
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

void kaypro_write_protect_disk() {
    asm {
        ld c, 28
        call 5
    }
}

unsigned int kaypro_get_readonly_vector() {
    asm {
        ld c, 29
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

unsigned int kaypro_get_dpb_addr() {
    asm {
        ld c, 31
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

unsigned char kaypro_get_user() {
    rt_e = 255;
    asm {
        ld c, 32
        ld hl, g_rt_e
        ld e, m
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void kaypro_set_user(unsigned char user) {
    rt_e = user;
    asm {
        ld c, 32
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

void kaypro_reset_drives(unsigned int drives) {
    rt_de = drives;
    asm {
        ld c, 37
        ld de, [g_rt_de]
        call 5
    }
}

unsigned char kaypro_open_file(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 15
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_close_file(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 16
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_search_first(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 17
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_search_next(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 18
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_delete_file(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 19
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_read_sequential(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 20
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_write_sequential(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 21
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_make_file(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 22
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_rename_file(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 23
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void kaypro_set_dma(unsigned char *addr) {
    rt_de = (unsigned int)addr;
    asm {
        ld c, 26
        ld de, [g_rt_de]
        call 5
    }
}

unsigned char kaypro_set_file_attributes(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 30
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_read_random(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 33
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_write_random(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 34
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char kaypro_write_random_fill(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 40
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void kaypro_file_size(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 35
        ld de, [g_rt_de]
        call 5
    }
}

void kaypro_set_random_record(struct kaypro_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 36
        ld de, [g_rt_de]
        call 5
    }
}
