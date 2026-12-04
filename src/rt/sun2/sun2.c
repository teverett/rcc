#include "sun2.h"

// Scratch cells the asm blocks below pass arguments through and read results from (g_<name> is
// M68kCodegen.h's label() for a global) - the same pattern src/rt/vectrex/vectrex.c uses for its
// own BIOS calls, since an asm block only reaches a C local/parameter through a named global,
// never through its frame slot directly. Not `static`: that mangles the emitted label into
// something other than the plain `g_<name>` these asm blocks reference by name.
int sun2_arg_;
int sun2_ret_;

int sun2_getc(void) {
    asm {
        movea.l 0x14.l,a0
        jsr (a0)
        move.l d0,g_sun2_ret_
    }
    return sun2_ret_;
}

int sun2_maygetc(void) {
    asm {
        movea.l 0x1c.l,a0
        jsr (a0)
        move.l d0,g_sun2_ret_
    }
    return sun2_ret_;
}

void sun2_putc(int c) {
    sun2_arg_ = c;
    asm {
        movea.l 0x18.l,a0
        move.l g_sun2_arg_,-(sp)
        jsr (a0)
        addq.l #4,sp
    }
}

int sun2_mayputc(int c) {
    sun2_arg_ = c;
    asm {
        movea.l 0x20.l,a0
        move.l g_sun2_arg_,-(sp)
        jsr (a0)
        addq.l #4,sp
        move.l d0,g_sun2_ret_
    }
    return sun2_ret_;
}

int sun2_fb_present(void) {
    unsigned int cell;
    cell = *(unsigned int *)0x7c;
    return *(int *)cell;
}

unsigned int sun2_fb_addr(void) {
    return *(unsigned int *)0x54;
}

int sun2_cursor_x(void) {
    unsigned int cell;
    cell = *(unsigned int *)0x40;
    return *(int *)cell;
}

int sun2_cursor_y(void) {
    unsigned int cell;
    cell = *(unsigned int *)0x44;
    return *(int *)cell;
}

void sun2_fwritechar(int c) {
    sun2_arg_ = c;
    asm {
        movea.l 0x50.l,a0
        move.l g_sun2_arg_,-(sp)
        jsr (a0)
        addq.l #4,sp
    }
}

void sun2_fwritestr(const char *s) {
    sun2_arg_ = (int)s;
    asm {
        movea.l 0x5c.l,a0
        move.l g_sun2_arg_,-(sp)
        jsr (a0)
        addq.l #4,sp
    }
}

void sun2_set_pixel(int x, int y) {
    unsigned char *byteAddr;
    unsigned char mask;
    byteAddr = (unsigned char *)(sun2_fb_addr() + y * (SUN2_FB_WIDTH / 8) + x / 8);
    mask = 0x80 >> (x % 8);
    *byteAddr = *byteAddr | mask;
}

void sun2_clear_pixel(int x, int y) {
    unsigned char *byteAddr;
    unsigned char mask;
    byteAddr = (unsigned char *)(sun2_fb_addr() + y * (SUN2_FB_WIDTH / 8) + x / 8);
    mask = ~(0x80 >> (x % 8));
    *byteAddr = *byteAddr & mask;
}

void sun2_fb_clear(void) {
    unsigned char *p;
    int i;
    p = (unsigned char *)sun2_fb_addr();
    for (i = 0; i < 131072; i++) p[i] = 0;
}

void sun2_initkey(void) {
    asm {
        movea.l 0x34.l,a0
        jsr (a0)
    }
}

int sun2_getkey(void) {
    asm {
        movea.l 0x30.l,a0
        jsr (a0)
        move.l d0,g_sun2_ret_
    }
    return sun2_ret_;
}

int sun2_keyboard_translation(void) {
    unsigned int cell;
    cell = *(unsigned int *)0x38;
    return *(unsigned int *)cell;
}

int sun2_keyboard_id(void) {
    unsigned int cell;
    cell = *(unsigned int *)0x3c;
    return *(unsigned char *)cell;
}
