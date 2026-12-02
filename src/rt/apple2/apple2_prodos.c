#include "apple2_prodos.h"

#include "apple2.h"

unsigned char pd_a;
unsigned char pd_x;

// JSR $BF00 followed by the command byte and parameter-list address, which
// the MLI reads from the instruction stream and skips on return, then RTS.
// mli_patch() fills in bytes 3-5 before every call.
unsigned char mli_trampoline[7] = {32, 0, 191, 0, 0, 0, 96};

// Stores `v` little-endian at p[0..1].
void pd_put(unsigned char *p, int v) {
    p[0] = v;
    p[1] = v >> 8;
}

int pd_get(unsigned char *p) {
    return p[0] + (p[1] * 256);
}

// Stores the low 24 bits of `v` little-endian at p[0..2].
void pd_put3(unsigned char *p, long v) {
    p[0] = v;
    p[1] = v >> 8;
    p[2] = v >> 16;
}

long pd_get3(unsigned char *p) {
    long v;
    v = p[2];
    v = (v << 8) | p[1];
    return (v << 8) | p[0];
}

void mli_patch(unsigned char cmd, int paramsAddr) {
    mli_trampoline[3] = cmd;
    pd_put(&mli_trampoline[4], paramsAddr);
}

int mli_call(unsigned char cmd, int paramsAddr) {
    mli_patch(cmd, paramsAddr);
    asm {
        jsr g_mli_trampoline
        sta g_pd_a
    }
    return pd_a;
}

// Sets the parameter count and calls the MLI on `params`.
int pd_call(unsigned char cmd, unsigned char *params, unsigned char count) {
    params[0] = count;
    return mli_call(cmd, a2_addr(params));
}

int pd_path(unsigned char *dest, char *s) {
    int n;
    n = 0;
    while (s[n] != 0 && n < 64) {
        dest[n + 1] = s[n];
        n = n + 1;
    }
    dest[0] = n;
    return a2_addr(dest);
}

unsigned char pd_create_params[12];

int pd_create(int pathname, unsigned char access, unsigned char fileType, int auxType, unsigned char storageType) {
    pd_put(&pd_create_params[1], pathname);
    pd_create_params[3] = access;
    pd_create_params[4] = fileType;
    pd_put(&pd_create_params[5], auxType);
    pd_create_params[7] = storageType;
    pd_put(&pd_create_params[8], 0);
    pd_put(&pd_create_params[10], 0);
    return pd_call(192, &pd_create_params[0], 7);  // CREATE, $C0
}

// DESTROY, SET_PREFIX and GET_PREFIX each take one 2-byte pointer.
unsigned char pd_ptr_params[3];

int pd_destroy(int pathname) {
    pd_put(&pd_ptr_params[1], pathname);
    return pd_call(193, &pd_ptr_params[0], 1);  // DESTROY, $C1
}

unsigned char pd_rename_params[5];

int pd_rename(int pathname, int newPathname) {
    pd_put(&pd_rename_params[1], pathname);
    pd_put(&pd_rename_params[3], newPathname);
    return pd_call(194, &pd_rename_params[0], 2);  // RENAME, $C2
}

unsigned char pd_set_info_params[14];

int pd_set_file_info(int pathname, unsigned char access, unsigned char fileType, int auxType, int modDate, int modTime) {
    pd_put(&pd_set_info_params[1], pathname);
    pd_set_info_params[3] = access;
    pd_set_info_params[4] = fileType;
    pd_put(&pd_set_info_params[5], auxType);
    pd_put3(&pd_set_info_params[7], 0);
    pd_put(&pd_set_info_params[10], modDate);
    pd_put(&pd_set_info_params[12], modTime);
    return pd_call(195, &pd_set_info_params[0], 7);  // SET_FILE_INFO, $C3
}

unsigned char pd_info_params[18];

int pd_get_file_info(int pathname) {
    pd_put(&pd_info_params[1], pathname);
    return pd_call(196, &pd_info_params[0], 10);  // GET_FILE_INFO, $C4
}

unsigned char pd_info_access() {
    return pd_info_params[3];
}

unsigned char pd_info_file_type() {
    return pd_info_params[4];
}

int pd_info_aux_type() {
    return pd_get(&pd_info_params[5]);
}

unsigned char pd_info_storage_type() {
    return pd_info_params[7];
}

int pd_info_blocks_used() {
    return pd_get(&pd_info_params[8]);
}

int pd_info_mod_date() {
    return pd_get(&pd_info_params[10]);
}

int pd_info_mod_time() {
    return pd_get(&pd_info_params[12]);
}

int pd_info_create_date() {
    return pd_get(&pd_info_params[14]);
}

int pd_info_create_time() {
    return pd_get(&pd_info_params[16]);
}

unsigned char pd_on_line_params[4];

int pd_on_line(unsigned char unitNum, int dataBuffer) {
    pd_on_line_params[1] = unitNum;
    pd_put(&pd_on_line_params[2], dataBuffer);
    return pd_call(197, &pd_on_line_params[0], 2);  // ON_LINE, $C5
}

int pd_set_prefix(int pathname) {
    pd_put(&pd_ptr_params[1], pathname);
    return pd_call(198, &pd_ptr_params[0], 1);  // SET_PREFIX, $C6
}

int pd_get_prefix(int dataBuffer) {
    pd_put(&pd_ptr_params[1], dataBuffer);
    return pd_call(199, &pd_ptr_params[0], 1);  // GET_PREFIX, $C7
}

unsigned char pd_open_params[6];

int pd_open(int pathname, int buffer) {
    pd_put(&pd_open_params[1], pathname);
    pd_put(&pd_open_params[3], buffer);
    pd_open_params[5] = 0;
    return pd_call(200, &pd_open_params[0], 3);  // OPEN, $C8
}

unsigned char pd_open_refnum() {
    return pd_open_params[5];
}

unsigned char pd_newline_params[4];

int pd_newline(unsigned char refNum, unsigned char enableMask, unsigned char newlineChar) {
    pd_newline_params[1] = refNum;
    pd_newline_params[2] = enableMask;
    pd_newline_params[3] = newlineChar;
    return pd_call(201, &pd_newline_params[0], 3);  // NEWLINE, $C9
}

// READ and WRITE share one layout: ref_num, data_buffer, request_count,
// trans_count.
void pd_io_setup(unsigned char *params, unsigned char refNum, int dataBuffer, int requestCount) {
    params[1] = refNum;
    pd_put(&params[2], dataBuffer);
    pd_put(&params[4], requestCount);
    pd_put(&params[6], 0);
}

unsigned char pd_read_params[8];

int pd_read(unsigned char refNum, int dataBuffer, int requestCount) {
    pd_io_setup(&pd_read_params[0], refNum, dataBuffer, requestCount);
    return pd_call(202, &pd_read_params[0], 4);  // READ, $CA
}

int pd_read_transcount() {
    return pd_get(&pd_read_params[6]);
}

unsigned char pd_write_params[8];

int pd_write(unsigned char refNum, int dataBuffer, int requestCount) {
    pd_io_setup(&pd_write_params[0], refNum, dataBuffer, requestCount);
    return pd_call(203, &pd_write_params[0], 4);  // WRITE, $CB
}

int pd_write_transcount() {
    return pd_get(&pd_write_params[6]);
}

unsigned char pd_close_params[2];

int pd_close(unsigned char refNum) {
    pd_close_params[1] = refNum;
    return pd_call(204, &pd_close_params[0], 1);  // CLOSE, $CC
}

unsigned char pd_flush_params[2];

int pd_flush(unsigned char refNum) {
    pd_flush_params[1] = refNum;
    return pd_call(205, &pd_flush_params[0], 1);  // FLUSH, $CD
}

unsigned char pd_mark_params[5];

int pd_set_mark(unsigned char refNum, long position) {
    pd_mark_params[1] = refNum;
    pd_put3(&pd_mark_params[2], position);
    return pd_call(206, &pd_mark_params[0], 2);  // SET_MARK, $CE
}

int pd_get_mark(unsigned char refNum) {
    pd_mark_params[1] = refNum;
    pd_put3(&pd_mark_params[2], 0);
    return pd_call(207, &pd_mark_params[0], 2);  // GET_MARK, $CF
}

long pd_mark() {
    return pd_get3(&pd_mark_params[2]);
}

unsigned char pd_eof_params[5];

int pd_set_eof(unsigned char refNum, long eof) {
    pd_eof_params[1] = refNum;
    pd_put3(&pd_eof_params[2], eof);
    return pd_call(208, &pd_eof_params[0], 2);  // SET_EOF, $D0
}

int pd_get_eof(unsigned char refNum) {
    pd_eof_params[1] = refNum;
    pd_put3(&pd_eof_params[2], 0);
    return pd_call(209, &pd_eof_params[0], 2);  // GET_EOF, $D1
}

long pd_eof() {
    return pd_get3(&pd_eof_params[2]);
}

unsigned char pd_buf_params[4];

int pd_set_buf(unsigned char refNum, int buffer) {
    pd_buf_params[1] = refNum;
    pd_put(&pd_buf_params[2], buffer);
    return pd_call(210, &pd_buf_params[0], 2);  // SET_BUF, $D2
}

int pd_get_buf(unsigned char refNum) {
    pd_buf_params[1] = refNum;
    pd_put(&pd_buf_params[2], 0);
    return pd_call(211, &pd_buf_params[0], 2);  // GET_BUF, $D3
}

int pd_buf() {
    return pd_get(&pd_buf_params[2]);
}

unsigned char pd_block_params[6];

int pd_block_call(unsigned char cmd, unsigned char unitNum, int dataBuffer, int blockNum) {
    pd_block_params[1] = unitNum;
    pd_put(&pd_block_params[2], dataBuffer);
    pd_put(&pd_block_params[4], blockNum);
    return pd_call(cmd, &pd_block_params[0], 3);
}

int pd_read_block(unsigned char unitNum, int dataBuffer, int blockNum) {
    return pd_block_call(128, unitNum, dataBuffer, blockNum);  // READ_BLOCK, $80
}

int pd_write_block(unsigned char unitNum, int dataBuffer, int blockNum) {
    return pd_block_call(129, unitNum, dataBuffer, blockNum);  // WRITE_BLOCK, $81
}

unsigned char pd_time_params[1];

int pd_get_time() {
    return pd_call(130, &pd_time_params[0], 0);  // GET_TIME, $82
}

unsigned char pd_int_params[4];

int pd_alloc_interrupt(int intCode) {
    pd_int_params[1] = 0;
    pd_put(&pd_int_params[2], intCode);
    return pd_call(64, &pd_int_params[0], 2);  // ALLOC_INTERRUPT, $40
}

unsigned char pd_int_num() {
    return pd_int_params[1];
}

int pd_dealloc_interrupt(unsigned char intNum) {
    pd_int_params[1] = intNum;
    return pd_call(65, &pd_int_params[0], 1);  // DEALLOC_INTERRUPT, $41
}

unsigned char pd_quit_params[7];

int pd_quit() {
    return pd_call(101, &pd_quit_params[0], 4);  // QUIT, $65
}

int pd_date() {
    asm {
        lda 49040  ; DATE low, $BF90
        sta g_pd_a
        lda 49041  ; DATE high, $BF91
        sta g_pd_x
    }
    return pd_a + (pd_x * 256);
}

int pd_time() {
    asm {
        lda 49042  ; TIME low (minute), $BF92
        sta g_pd_a
        lda 49043  ; TIME high (hour), $BF93
        sta g_pd_x
    }
    return pd_a + (pd_x * 256);
}

unsigned char pd_level() {
    asm {
        lda 49044  ; LEVEL, $BF94
        sta g_pd_a
    }
    return pd_a;
}

void pd_set_level(unsigned char level) {
    pd_a = level;
    asm {
        lda g_pd_a
        sta 49044  ; LEVEL, $BF94
    }
}

unsigned char pd_machid() {
    asm {
        lda 49048  ; MACHID, $BF98
        sta g_pd_a
    }
    return pd_a;
}

unsigned char pd_devnum() {
    asm {
        lda 48944  ; DEVNUM, $BF30
        sta g_pd_a
    }
    return pd_a;
}

unsigned char pd_kversion() {
    asm {
        lda 49151  ; KVERSION, $BFFF
        sta g_pd_a
    }
    return pd_a;
}
