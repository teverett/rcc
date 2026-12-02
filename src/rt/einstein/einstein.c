#include "einstein.h"

unsigned char rt_a;
unsigned char rt_e;
unsigned int rt_de;
unsigned int rt_hl;

char einstein_getc() {
    asm {
        ld c, 1
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void einstein_putc(char c) {
    rt_e = c;
    asm {
        ld c, 2
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

void einstein_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        einstein_putc(s[i]);
        i = i + 1;
    }
}

void einstein_print(char *s) {
    rt_de = (unsigned int)s;
    asm {
        ld c, 9
        ld de, [g_rt_de]
        call 5
    }
}

unsigned char einstein_direct_io(unsigned char c) {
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

unsigned char einstein_get_iobyte() {
    asm {
        ld c, 7
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void einstein_set_iobyte(unsigned char b) {
    rt_e = b;
    asm {
        ld c, 8
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

char einstein_reader_in() {
    asm {
        ld c, 3
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void einstein_punch_out(char c) {
    rt_e = c;
    asm {
        ld c, 4
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

void einstein_list_out(char c) {
    rt_e = c;
    asm {
        ld c, 5
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

void einstein_read_line(unsigned char *buf) {
    rt_de = (unsigned int)buf;
    asm {
        ld c, 10
        ld de, [g_rt_de]
        call 5
    }
}

unsigned char einstein_const() {
    asm {
        ld c, 11
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void einstein_warm_boot() {
    asm {
        ld c, 0
        call 5
    }
}

unsigned int einstein_version() {
    asm {
        ld c, 12
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

void einstein_reset_disk() {
    asm {
        ld c, 13
        call 5
    }
}

void einstein_select_disk(unsigned char drive) {
    rt_e = drive;
    asm {
        ld c, 14
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

unsigned char einstein_get_disk() {
    asm {
        ld c, 25
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned int einstein_get_login_vector() {
    asm {
        ld c, 24
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

unsigned int einstein_get_alloc_addr() {
    asm {
        ld c, 27
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

void einstein_write_protect_disk() {
    asm {
        ld c, 28
        call 5
    }
}

unsigned int einstein_get_readonly_vector() {
    asm {
        ld c, 29
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

unsigned int einstein_get_dpb_addr() {
    asm {
        ld c, 31
        call 5
        ld [g_rt_hl], hl
    }
    return rt_hl;
}

unsigned char einstein_get_user() {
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

void einstein_set_user(unsigned char user) {
    rt_e = user;
    asm {
        ld c, 32
        ld hl, g_rt_e
        ld e, m
        call 5
    }
}

void einstein_reset_drives(unsigned int drives) {
    rt_de = drives;
    asm {
        ld c, 37
        ld de, [g_rt_de]
        call 5
    }
}

unsigned char einstein_open_file(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 15
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_close_file(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 16
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_search_first(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 17
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_search_next(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 18
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_delete_file(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 19
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_read_sequential(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 20
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_write_sequential(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 21
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_make_file(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 22
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_rename_file(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 23
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void einstein_set_dma(unsigned char *addr) {
    rt_de = (unsigned int)addr;
    asm {
        ld c, 26
        ld de, [g_rt_de]
        call 5
    }
}

unsigned char einstein_set_file_attributes(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 30
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_read_random(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 33
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_write_random(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 34
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char einstein_write_random_fill(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 40
        ld de, [g_rt_de]
        call 5
        ld [g_rt_a], a
    }
    return rt_a;
}

void einstein_file_size(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 35
        ld de, [g_rt_de]
        call 5
    }
}

void einstein_set_random_record(struct einstein_fcb *fcb) {
    rt_de = (unsigned int)fcb;
    asm {
        ld c, 36
        ld de, [g_rt_de]
        call 5
    }
}
