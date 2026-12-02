#include "bbc.h"

unsigned char bbc_args_a;
unsigned char bbc_args_carry;
unsigned char bbc_args_handle;
int bbc_args_addr;
int bbc_args_count;
long bbc_args_long;
long bbc_gbpb_next;

// OSARGS with its zero-page control block at $70-$73 loaded from, and copied back into,
// bbc_args_long.
void bbc_osargs(unsigned char a, unsigned char handle) {
    bbc_args_a = a;
    bbc_args_handle = handle;
    asm {
        lda g_bbc_args_long
        sta 112
        lda g_bbc_args_long+1
        sta 113
        lda g_bbc_args_long+2
        sta 114
        lda g_bbc_args_long+3
        sta 115
        ldxi 112
        ldy g_bbc_args_handle
        lda g_bbc_args_a
        jsr 65498  ; OSARGS, $FFDA
        sta g_bbc_args_a
        lda 112
        sta g_bbc_args_long
        lda 113
        sta g_bbc_args_long+1
        lda 114
        sta g_bbc_args_long+2
        lda 115
        sta g_bbc_args_long+3
    }
}

unsigned char bbc_filing_system() {
    bbc_osargs(0, 0);
    return bbc_args_a;
}

long bbc_osargs_ptr(unsigned char handle) {
    bbc_osargs(0, handle);
    return bbc_args_long;
}

void bbc_osargs_set_ptr(unsigned char handle, long ptr) {
    bbc_args_long = ptr;
    bbc_osargs(1, handle);
}

long bbc_osargs_ext(unsigned char handle) {
    bbc_osargs(2, handle);
    return bbc_args_long;
}

void bbc_osargs_flush(unsigned char handle) {
    bbc_osargs(255, handle);
}

int bbc_command_tail() {
    bbc_osargs(1, 0);
    asm {
        lda g_bbc_args_long
        sta g_bbc_args_addr
        lda g_bbc_args_long+1
        sta g_bbc_args_addr+1
    }
    return bbc_args_addr;
}

// OSGBPB's 13-byte control block: handle, data address (4), count (4), sequential pointer (4).
unsigned char bbc_gbpb_block[13];

// Issues OSGBPB `op` with the block built from bbc_args_handle/_addr/_count/_long. Returns the
// count field on exit; the pointer field on exit is left in bbc_gbpb_next.
int bbc_osgbpb(unsigned char op) {
    bbc_args_a = op;
    asm {
        lda g_bbc_args_handle
        sta g_bbc_gbpb_block
        lda g_bbc_args_addr
        sta g_bbc_gbpb_block+1
        lda g_bbc_args_addr+1
        sta g_bbc_gbpb_block+2
        lda g_bbc_args_count
        sta g_bbc_gbpb_block+5
        lda g_bbc_args_count+1
        sta g_bbc_gbpb_block+6
        lda g_bbc_args_long
        sta g_bbc_gbpb_block+9
        lda g_bbc_args_long+1
        sta g_bbc_gbpb_block+10
        lda g_bbc_args_long+2
        sta g_bbc_gbpb_block+11
        lda g_bbc_args_long+3
        sta g_bbc_gbpb_block+12
        ldai 0
        sta g_bbc_gbpb_block+3
        sta g_bbc_gbpb_block+4
        sta g_bbc_gbpb_block+7
        sta g_bbc_gbpb_block+8
        ldxi g_bbc_gbpb_block
        ldyi_hi g_bbc_gbpb_block
        lda g_bbc_args_a
        jsr 65489  ; OSGBPB, $FFD1
        ldai 0
        bcc bbc_osgbpb_cc
        ldai 1
bbc_osgbpb_cc:
        sta g_bbc_args_carry
        lda g_bbc_gbpb_block+5
        sta g_bbc_args_count
        lda g_bbc_gbpb_block+6
        sta g_bbc_args_count+1
        lda g_bbc_gbpb_block+9
        sta g_bbc_gbpb_next
        lda g_bbc_gbpb_block+10
        sta g_bbc_gbpb_next+1
        lda g_bbc_gbpb_block+11
        sta g_bbc_gbpb_next+2
        lda g_bbc_gbpb_block+12
        sta g_bbc_gbpb_next+3
    }
    return bbc_args_count;
}

int bbc_osgbpb_transfer(unsigned char op, unsigned char handle, int bufAddr, int count, long ptr) {
    bbc_args_handle = handle;
    bbc_args_addr = bufAddr;
    bbc_args_count = count;
    bbc_args_long = ptr;
    return bbc_osgbpb(op);
}

void bbc_osgbpb_write(unsigned char handle, int bufAddr, int count) {
    bbc_osgbpb_transfer(2, handle, bufAddr, count, 0);
}

int bbc_osgbpb_read(unsigned char handle, int bufAddr, int count) {
    return bbc_osgbpb_transfer(4, handle, bufAddr, count, 0);
}

void bbc_osgbpb_write_at(unsigned char handle, int bufAddr, int count, long ptr) {
    bbc_osgbpb_transfer(1, handle, bufAddr, count, ptr);
}

int bbc_osgbpb_read_at(unsigned char handle, int bufAddr, int count, long ptr) {
    return bbc_osgbpb_transfer(3, handle, bufAddr, count, ptr);
}

unsigned char bbc_osgbpb_title(int bufAddr) {
    bbc_osgbpb_transfer(5, 0, bufAddr, 0, 0);
    return bbc_args_carry;
}

unsigned char bbc_osgbpb_dir(int bufAddr) {
    bbc_osgbpb_transfer(6, 0, bufAddr, 0, 0);
    return bbc_args_carry;
}

unsigned char bbc_osgbpb_lib(int bufAddr) {
    bbc_osgbpb_transfer(7, 0, bufAddr, 0, 0);
    return bbc_args_carry;
}

int bbc_osgbpb_names(int bufAddr, int count, long start) {
    return bbc_osgbpb_transfer(8, 0, bufAddr, count, start);
}

long bbc_osgbpb_next() {
    return bbc_gbpb_next;
}
