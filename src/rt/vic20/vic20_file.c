#include "vic20.h"

// SAVE takes the start address through a zero-page pointer; $FB-$FC is in the four bytes
// ($FB-$FE) neither the KERNAL nor BASIC uses.
#define SAVE_PTR 0xFBu

unsigned char file_a;
unsigned char file_x;
unsigned char file_y;
unsigned int file_w;
unsigned int file_end;

void v20_setlfs(unsigned char lfn, unsigned char device, unsigned char secondary) {
    file_a = lfn;
    file_x = device;
    file_y = secondary;
    asm {
        lda g_file_a
        ldx g_file_x
        ldy g_file_y
        jsr 0xFFBA  ; SETLFS
    }
}

void v20_setnam(char *name) {
    unsigned char n;
    n = 0;
    while (name[n] != 0) {
        n = n + 1;
    }
    file_a = n;
    file_w = (unsigned int)name;
    asm {
        lda g_file_a
        ldx g_file_w
        ldy g_file_w+1
        jsr 0xFFBD  ; SETNAM
    }
}

// Each call below that can fail returns with carry set and the KERNAL error number in A; the
// asm stores that number, or 0 when carry is clear, in file_a.

unsigned char v20_open_file() {
    asm {
        jsr 0xFFC0  ; OPEN
        bcs v20_open_err
        ldai 0
v20_open_err:
        sta g_file_a
    }
    return file_a;
}

unsigned char v20_open(unsigned char lfn, unsigned char device, unsigned char secondary, char *name) {
    v20_setlfs(lfn, device, secondary);
    v20_setnam(name);
    return v20_open_file();
}

void v20_close(unsigned char lfn) {
    file_a = lfn;
    asm {
        lda g_file_a
        jsr 0xFFC3  ; CLOSE
    }
}

unsigned char v20_chkin(unsigned char lfn) {
    file_x = lfn;
    asm {
        ldx g_file_x
        jsr 0xFFC6  ; CHKIN
        bcs v20_chkin_err
        ldai 0
v20_chkin_err:
        sta g_file_a
    }
    return file_a;
}

unsigned char v20_chkout(unsigned char lfn) {
    file_x = lfn;
    asm {
        ldx g_file_x
        jsr 0xFFC9  ; CHKOUT
        bcs v20_chkout_err
        ldai 0
v20_chkout_err:
        sta g_file_a
    }
    return file_a;
}

void v20_clrchn() {
    asm {
        jsr 0xFFCC  ; CLRCHN
    }
}

void v20_clall() {
    asm {
        jsr 0xFFE7  ; CLALL
    }
}

// LOAD with A = 0 (load) or 1 (verify); a secondary address of 0 loads at X/Y, 1 at the file's
// own address. X/Y return the end address.
static unsigned char load(char *name, unsigned char device, unsigned char secondary, unsigned char verify,
                          unsigned int addr) {
    v20_setlfs(0, device, secondary);
    v20_setnam(name);
    file_a = verify;
    file_w = addr;
    asm {
        lda g_file_a
        ldx g_file_w
        ldy g_file_w+1
        jsr 0xFFD5  ; LOAD
        stx g_file_end
        sty g_file_end+1
        bcs v20_load_err
        ldai 0
v20_load_err:
        sta g_file_a
    }
    return file_a;
}

unsigned char v20_load(char *name, unsigned char device) {
    return load(name, device, 1, 0, 0);
}

unsigned char v20_load_at(char *name, unsigned char device, unsigned int addr) {
    return load(name, device, 0, 0, addr);
}

unsigned char v20_verify(char *name, unsigned char device) {
    return load(name, device, 1, 1, 0);
}

unsigned int v20_load_end() {
    return file_end;
}

// SAVE takes the zero-page address of the start pointer in A and the end address in X/Y.
unsigned char v20_save(char *name, unsigned char device, unsigned int start, unsigned int end) {
    v20_setlfs(0, device, 0);
    v20_setnam(name);
    *(unsigned int *)SAVE_PTR = start;
    file_w = end;
    asm {
        ldai 0xFB
        ldx g_file_w
        ldy g_file_w+1
        jsr 0xFFD8  ; SAVE
        bcs v20_save_err
        ldai 0
v20_save_err:
        sta g_file_a
    }
    return file_a;
}
