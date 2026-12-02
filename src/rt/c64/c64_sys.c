#include "c64.h"

// RDTIM returns the clock's low byte ($A2) in A, the middle byte ($A1) in X and the high byte
// ($A0) in Y; SETTIM takes them the same way.
unsigned long c64_rdtim() {
    unsigned long t;
    t = c64_kernal(C64_RDTIM, 0, 0, 0, 0);
    t = t | ((unsigned long)c64_kernal_x() << 8);
    t = t | ((unsigned long)c64_kernal_y() << 16);
    return t;
}

void c64_settim(unsigned long jiffies) {
    c64_kernal(C64_SETTIM, jiffies & 255, (jiffies >> 8) & 255, (jiffies >> 16) & 255, 0);
}

void c64_udtim() {
    c64_kernal(C64_UDTIM, 0, 0, 0, 0);
}

void c64_scnkey() {
    c64_kernal(C64_SCNKEY, 0, 0, 0, 0);
}

unsigned int c64_memtop() {
    c64_kernal(C64_MEMTOP, 0, 0, 0, 1);
    return c64_kernal_x() | (c64_kernal_y() << 8);
}

void c64_set_memtop(unsigned int addr) {
    c64_kernal(C64_MEMTOP, 0, addr & 255, addr >> 8, 0);
}

unsigned int c64_membot() {
    c64_kernal(C64_MEMBOT, 0, 0, 0, 1);
    return c64_kernal_x() | (c64_kernal_y() << 8);
}

void c64_set_membot(unsigned int addr) {
    c64_kernal(C64_MEMBOT, 0, addr & 255, addr >> 8, 0);
}

unsigned int c64_iobase() {
    c64_kernal(C64_IOBASE, 0, 0, 0, 0);
    return c64_kernal_x() | (c64_kernal_y() << 8);
}

void c64_setmsg(unsigned char flags) {
    c64_kernal(C64_SETMSG, flags, 0, 0, 0);
}

void c64_settmo(unsigned char flags) {
    c64_kernal(C64_SETTMO, flags, 0, 0, 0);
}

void c64_vector_read(unsigned char *table) {
    unsigned int p;
    p = (unsigned int)table;
    c64_kernal(C64_VECTOR, 0, p & 255, p >> 8, 1);
}

void c64_vector_write(unsigned char *table) {
    unsigned int p;
    p = (unsigned int)table;
    c64_kernal(C64_VECTOR, 0, p & 255, p >> 8, 0);
}

void c64_restor() {
    c64_kernal(C64_RESTOR, 0, 0, 0, 0);
}

void c64_cint() {
    c64_kernal(C64_CINT, 0, 0, 0, 0);
}

void c64_ioinit() {
    c64_kernal(C64_IOINIT, 0, 0, 0, 0);
}
