#include "amiga.h"

// Scratch cells the asm blocks below pass arguments through and read results from (g_<name> is
// M68kCodegen.h's label() for a global) - see sun2.c's own identical comment on why these can't
// be `static`.
int amiga_exec_base_;
int amiga_dos_base_;
int amiga_arg0_;
int amiga_arg1_;
char amiga_putchar_buf_;

int amiga_open_dos(void) {
    char *dosLibraryName;
    dosLibraryName = "dos.library";
    amiga_arg0_ = (int)dosLibraryName;
    amiga_arg1_ = 0;  // version 0: any version will do
    asm {
        movea.l 4.l,a6
        movea.l g_amiga_arg0_,a1
        move.l g_amiga_arg1_,d0
        jsr -552(a6)
        move.l d0,g_amiga_dos_base_
    }
    return amiga_dos_base_;
}

void amiga_close_dos(void) {
    amiga_arg0_ = amiga_dos_base_;
    asm {
        movea.l 4.l,a6
        movea.l g_amiga_arg0_,a1
        jsr -414(a6)
    }
}

int amiga_putchar(int c) {
    amiga_putchar_buf_ = c;
    amiga_arg0_ = (int)&amiga_putchar_buf_;
    asm {
        movea.l g_amiga_dos_base_,a6
        jsr -60(a6)
        move.l d0,d1
        move.l g_amiga_arg0_,d2
        moveq #1,d3
        jsr -48(a6)
    }
    return c;
}

void amiga_puts(const char *s) {
    char *p;
    p = (char *)s;
    while (*p) {
        amiga_putchar(*p);
        p = p + 1;
    }
}
