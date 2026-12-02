#include "vic20.h"

unsigned char sys_a;
unsigned int sys_w;
unsigned long sys_t;

// RDTIM returns the clock's low byte ($A2) in A, the middle byte ($A1) in X and the high byte
// ($A0) in Y; SETTIM takes them the same way.
unsigned long v20_rdtim() {
    asm {
        jsr 0xFFDE  ; RDTIM
        sta g_sys_t
        stx g_sys_t+1
        sty g_sys_t+2
        ldai 0
        sta g_sys_t+3
    }
    return sys_t;
}

void v20_settim(unsigned long jiffies) {
    sys_t = jiffies;
    asm {
        lda g_sys_t
        ldx g_sys_t+1
        ldy g_sys_t+2
        jsr 0xFFDB  ; SETTIM
    }
}

void v20_udtim() {
    asm {
        jsr 0xFFEA  ; UDTIM
    }
}

void v20_scnkey() {
    asm {
        jsr 0xFF9F  ; SCNKEY
    }
}

// MEMTOP and MEMBOT read the address into X/Y with carry set and set it from X/Y with carry clear.
unsigned int v20_memtop() {
    asm {
        sec
        jsr 0xFF99  ; MEMTOP
        stx g_sys_w
        sty g_sys_w+1
    }
    return sys_w;
}

void v20_set_memtop(unsigned int addr) {
    sys_w = addr;
    asm {
        ldx g_sys_w
        ldy g_sys_w+1
        clc
        jsr 0xFF99  ; MEMTOP
    }
}

unsigned int v20_membot() {
    asm {
        sec
        jsr 0xFF9C  ; MEMBOT
        stx g_sys_w
        sty g_sys_w+1
    }
    return sys_w;
}

void v20_set_membot(unsigned int addr) {
    sys_w = addr;
    asm {
        ldx g_sys_w
        ldy g_sys_w+1
        clc
        jsr 0xFF9C  ; MEMBOT
    }
}

unsigned int v20_iobase() {
    asm {
        jsr 0xFFF3  ; IOBASE
        stx g_sys_w
        sty g_sys_w+1
    }
    return sys_w;
}

void v20_setmsg(unsigned char flags) {
    sys_a = flags;
    asm {
        lda g_sys_a
        jsr 0xFF90  ; SETMSG
    }
}

void v20_settmo(unsigned char flags) {
    sys_a = flags;
    asm {
        lda g_sys_a
        jsr 0xFFA2  ; SETTMO
    }
}

// VECTOR copies the RAM vectors to the table at X/Y with carry set, and from it with carry clear.
void v20_vector_read(unsigned char *table) {
    sys_w = (unsigned int)table;
    asm {
        ldx g_sys_w
        ldy g_sys_w+1
        sec
        jsr 0xFF8D  ; VECTOR
    }
}

void v20_vector_write(unsigned char *table) {
    sys_w = (unsigned int)table;
    asm {
        ldx g_sys_w
        ldy g_sys_w+1
        clc
        jsr 0xFF8D  ; VECTOR
    }
}

void v20_restor() {
    asm {
        jsr 0xFF8A  ; RESTOR
    }
}
