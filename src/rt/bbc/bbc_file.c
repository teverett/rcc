#include "bbc.h"

// Staging globals. Control blocks are filled from and read back into these by asm byte copies,
// which keeps this object small enough to leave room for a program below MODE 7's screen.
unsigned char bbc_file_a;
unsigned char bbc_file_carry;
unsigned char bbc_file_handle;
unsigned char bbc_file_attr;
int bbc_file_addr;
int bbc_file_count;
int bbc_file_load;
int bbc_file_exec;

// CR-terminated filename shared by OSFIND and OSFILE.
unsigned char bbc_name_buf[39];

void bbc_set_filename(char *name) {
    int i;
    i = 0;
    while (name[i] != 0 && i < 38) {
        bbc_name_buf[i] = name[i];
        i = i + 1;
    }
    bbc_name_buf[i] = 13;
}

unsigned char bbc_osfind_open(char *name, unsigned char mode) {
    bbc_set_filename(name);
    bbc_file_a = mode;
    asm {
        ldxi g_bbc_name_buf
        ldyi_hi g_bbc_name_buf
        lda g_bbc_file_a
        jsr 65486  ; OSFIND, $FFCE
        sta g_bbc_file_a
    }
    return bbc_file_a;
}

void bbc_osfind_close(unsigned char handle) {
    bbc_file_handle = handle;
    asm {
        ldy g_bbc_file_handle
        ldai 0
        jsr 65486  ; OSFIND, $FFCE
    }
}

unsigned char bbc_osbget(unsigned char handle) {
    bbc_file_handle = handle;
    asm {
        ldy g_bbc_file_handle
        jsr 65495  ; OSBGET, $FFD7
        sta g_bbc_file_a
        ldai 0
        bcc bbc_osbget_cc
        ldai 1
bbc_osbget_cc:
        sta g_bbc_file_carry
    }
    return bbc_file_a;
}

unsigned char bbc_osbget_eof() {
    return bbc_file_carry;
}

void bbc_osbput(unsigned char handle, unsigned char b) {
    bbc_file_handle = handle;
    bbc_file_a = b;
    asm {
        ldy g_bbc_file_handle
        lda g_bbc_file_a
        jsr 65492  ; OSBPUT, $FFD4
    }
}

unsigned char bbc_eof(unsigned char handle) {
    return bbc_osbyte(127, handle, 0) != 0;
}

// OSFILE's 18-byte control block: filename address (2), load address (4), execution address (4),
// start address or length (4), end address or attributes (4). bbc_osfile() fills it from
// bbc_name_buf, bbc_file_load, bbc_file_exec, bbc_file_addr (start), bbc_file_count (end) and
// bbc_file_attr (the attribute byte, ORed into the end address's low byte), every other byte 0.
unsigned char bbc_file_block[18];

unsigned char bbc_osfile(unsigned char op) {
    bbc_file_a = op;
    asm {
        ldai g_bbc_name_buf
        sta g_bbc_file_block
        ldai_hi g_bbc_name_buf
        sta g_bbc_file_block+1
        lda g_bbc_file_load
        sta g_bbc_file_block+2
        lda g_bbc_file_load+1
        sta g_bbc_file_block+3
        lda g_bbc_file_exec
        sta g_bbc_file_block+6
        lda g_bbc_file_exec+1
        sta g_bbc_file_block+7
        lda g_bbc_file_addr
        sta g_bbc_file_block+10
        lda g_bbc_file_addr+1
        sta g_bbc_file_block+11
        lda g_bbc_file_count
        ora g_bbc_file_attr
        sta g_bbc_file_block+14
        lda g_bbc_file_count+1
        sta g_bbc_file_block+15
        ldai 0
        sta g_bbc_file_block+4
        sta g_bbc_file_block+5
        sta g_bbc_file_block+8
        sta g_bbc_file_block+9
        sta g_bbc_file_block+12
        sta g_bbc_file_block+13
        sta g_bbc_file_block+16
        sta g_bbc_file_block+17
        ldxi g_bbc_file_block
        ldyi_hi g_bbc_file_block
        lda g_bbc_file_a
        jsr 65501  ; OSFILE, $FFDD
        sta g_bbc_file_a
    }
    return bbc_file_a;
}

unsigned char bbc_osfile_fields(unsigned char op, char *name, int loadAddr, int execAddr, unsigned char attributes) {
    bbc_set_filename(name);
    bbc_file_load = loadAddr;
    bbc_file_exec = execAddr;
    bbc_file_addr = 0;
    bbc_file_count = 0;
    bbc_file_attr = attributes;
    return bbc_osfile(op);
}

unsigned char bbc_osfile_save(char *name, int start, int end, int loadAddr, int execAddr) {
    bbc_set_filename(name);
    bbc_file_load = loadAddr;
    bbc_file_exec = execAddr;
    bbc_file_addr = start;
    bbc_file_count = end;
    bbc_file_attr = 0;
    return bbc_osfile(0);
}

// A nonzero low byte at XY+6 makes OSFILE &FF load at the file's own load address.
unsigned char bbc_osfile_load(char *name) {
    return bbc_osfile_fields(255, name, 0, 255, 0);
}

unsigned char bbc_osfile_load_at(char *name, int addr) {
    return bbc_osfile_fields(255, name, addr, 0, 0);
}

unsigned char bbc_osfile_info(char *name) {
    return bbc_osfile_fields(5, name, 0, 0, 0);
}

unsigned char bbc_osfile_delete(char *name) {
    return bbc_osfile_fields(6, name, 0, 0, 0);
}

unsigned char bbc_osfile_set_load(char *name, int loadAddr) {
    return bbc_osfile_fields(2, name, loadAddr, 0, 0);
}

unsigned char bbc_osfile_set_exec(char *name, int execAddr) {
    return bbc_osfile_fields(3, name, 0, execAddr, 0);
}

unsigned char bbc_osfile_write_info(char *name, int loadAddr, int execAddr, unsigned char attributes) {
    return bbc_osfile_fields(1, name, loadAddr, execAddr, attributes);
}

unsigned char bbc_osfile_set_attributes(char *name, unsigned char attributes) {
    return bbc_osfile_fields(4, name, 0, 0, attributes);
}

int bbc_osfile_load_address() {
    return bbc_file_block[2] | (bbc_file_block[3] << 8);
}

int bbc_osfile_exec_address() {
    return bbc_file_block[6] | (bbc_file_block[7] << 8);
}

int bbc_osfile_length() {
    return bbc_file_block[10] | (bbc_file_block[11] << 8);
}

unsigned char bbc_osfile_attributes() {
    return bbc_file_block[14];
}
