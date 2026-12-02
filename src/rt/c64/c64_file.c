#include "c64.h"

// SAVE takes the start address through a zero-page pointer; $FB-$FC is in the four bytes the
// KERNAL and BASIC leave free for user programs (FREKZP, $FB-$FE).
#define SAVE_PTR 0xFBu

static unsigned int load_end;

void c64_setlfs(unsigned char lfn, unsigned char device, unsigned char secondary) {
    c64_kernal(C64_SETLFS, lfn, device, secondary, 0);
}

void c64_setnam(char *name) {
    unsigned int p;
    unsigned char n;
    n = 0;
    while (name[n] != 0) {
        n = n + 1;
    }
    p = (int)name;
    c64_kernal(C64_SETNAM, n, p & 255, p >> 8, 0);
}

// The error number in A when the call returned with carry set, else 0.
static unsigned char kernal_error(unsigned char a) {
    if (c64_kernal_carry()) return a;
    return 0;
}

unsigned char c64_open_file() {
    return kernal_error(c64_kernal(C64_OPEN, 0, 0, 0, 0));
}

unsigned char c64_open(unsigned char lfn, unsigned char device, unsigned char secondary, char *name) {
    c64_setlfs(lfn, device, secondary);
    c64_setnam(name);
    return c64_open_file();
}

void c64_close(unsigned char lfn) {
    c64_kernal(C64_CLOSE, lfn, 0, 0, 0);
}

unsigned char c64_chkin(unsigned char lfn) {
    return kernal_error(c64_kernal(C64_CHKIN, 0, lfn, 0, 0));
}

unsigned char c64_chkout(unsigned char lfn) {
    return kernal_error(c64_kernal(C64_CHKOUT, 0, lfn, 0, 0));
}

void c64_clrchn() {
    c64_kernal(C64_CLRCHN, 0, 0, 0, 0);
}

void c64_clall() {
    c64_kernal(C64_CLALL, 0, 0, 0, 0);
}

// LOAD with A = 0 (load) or 1 (verify); a secondary address of 0 loads at X/Y, 1 at the file's
// own address. X/Y return the end address.
static unsigned char load(char *name, unsigned char device, unsigned char secondary, unsigned char verify,
                          unsigned int addr) {
    unsigned char a;
    c64_setlfs(0, device, secondary);
    c64_setnam(name);
    a = c64_kernal(C64_LOAD, verify, addr & 255, addr >> 8, 0);
    load_end = c64_kernal_x() | (c64_kernal_y() << 8);
    return kernal_error(a);
}

unsigned char c64_load(char *name, unsigned char device) {
    return load(name, device, 1, 0, 0);
}

unsigned char c64_load_at(char *name, unsigned char device, unsigned int addr) {
    return load(name, device, 0, 0, addr);
}

unsigned char c64_verify(char *name, unsigned char device) {
    return load(name, device, 1, 1, 0);
}

unsigned int c64_load_end() {
    return load_end;
}

unsigned char c64_save(char *name, unsigned char device, unsigned int start, unsigned int end) {
    c64_setlfs(0, device, 0);
    c64_setnam(name);
    *(unsigned char *)SAVE_PTR = start & 255;
    *(unsigned char *)(SAVE_PTR + 1) = start >> 8;
    return kernal_error(c64_kernal(C64_SAVE, SAVE_PTR, end & 255, end >> 8, 0));
}
