#include "msdos.h"

// Staging cells for an INT 21h call's argument/result words. rt_w holds the
// primary result; rt_w2-rt_w5 hold the arguments a call needs staged before
// its asm { } block runs.
int rt_w;
int rt_w2;
int rt_w3;
int rt_w4;
int rt_w5;

// Shared I/O staging buffer for dos_read()/dos_write()/dos_print().
unsigned char rt_buf[256];
// ASCIIZ staging for path arguments, copied in by copy_name().
char rt_name[128];
char rt_name2[128];
// INT 21h/0Ah's buffer: byte 0 = max chars in, byte 1 = chars read (set by
// DOS), bytes 2.. = the chars plus the CR DOS adds.
unsigned char rt_line[258];
// Disk transfer area for find-first/find-next: 15h attribute, 16h time,
// 18h date, 1Ah size (dword), 1Eh ASCIIZ name.
unsigned char rt_dta[43];
// INT 21h/47h's 64-byte current-directory buffer.
char rt_cwd[64];
// INT 21h/36h results: sectors per cluster, free clusters, bytes per
// sector, total clusters.
unsigned int rt_disk[4];
unsigned int rt_ftime;
unsigned int rt_fdate;
unsigned int rt_ioctl;
unsigned int rt_vec_seg;
unsigned int rt_vec_off;
int rt_mem_err;
unsigned int rt_mem_largest;
// INT 21h/4Bh parameter block: environment segment, then far pointers to the
// command tail and the two FCBs.
unsigned int rt_exec_block[7];
// Command tail: length byte, text, CR.
unsigned char rt_exec_tail[128];
unsigned char rt_exec_fcb[40];
// SP saved across INT 21h/4Bh, which DOS 2.x returns from with every
// register but CS:IP destroyed.
unsigned int rt_exec_sp;
unsigned char rt_exec_code;
unsigned char rt_exec_type;

void copy_name(char *dst, char *src) {
    int i;
    i = 0;
    while (src[i] != 0 && i < 127) {
        dst[i] = src[i];
        i = i + 1;
    }
    dst[i] = 0;
}

unsigned char dos_buf_get(unsigned char i) {
    return rt_buf[i];
}

void dos_buf_set(unsigned char i, unsigned char value) {
    rt_buf[i] = value;
}

// ---- Console and character devices ----

void dos_putchar(unsigned char c) {
    rt_w = c;
    asm {
        mov dl, [g_rt_w]
        mov ah, 0x02
        int 0x21
    }
}

void dos_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        dos_putchar(s[i]);
        i = i + 1;
    }
}

void dos_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0 && i < 255) {
        rt_buf[i] = s[i];
        i = i + 1;
    }
    rt_buf[i] = '$';
    asm {
        mov dx, g_rt_buf
        mov ah, 0x09
        int 0x21
    }
}

unsigned char dos_getchar() {
    asm {
        mov ah, 0x01
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_getch() {
    asm {
        mov ah, 0x08
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_getch_raw() {
    asm {
        mov ah, 0x07
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_gets(char *buf, unsigned char maxlen) {
    int i;
    rt_line[0] = maxlen;
    asm {
        mov dx, g_rt_line
        mov ah, 0x0A
        int 0x21
    }
    i = 0;
    while (i < rt_line[1]) {
        buf[i] = rt_line[i + 2];
        i = i + 1;
    }
    buf[i] = 0;
    return rt_line[1];
}

unsigned char dos_kbhit() {
    asm {
        mov ah, 0x0B
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w != 0;
}

int dos_direct_input() {
    asm {
        mov dl, 0xFF
        mov ah, 0x06
        int 0x21
        jz DOS_DIRIN_NONE
        mov ah, 0
        mov [g_rt_w], ax
        jmp DOS_DIRIN_DONE
DOS_DIRIN_NONE:
        mov ax, 0xFFFF
        mov [g_rt_w], ax
DOS_DIRIN_DONE:
    }
    return rt_w;
}

void dos_direct_output(unsigned char c) {
    rt_w = c;
    asm {
        mov dl, [g_rt_w]
        mov ah, 0x06
        int 0x21
    }
}

void dos_flush_input() {
    asm {
        mov ax, 0x0C00
        int 0x21
    }
}

unsigned char dos_aux_getchar() {
    asm {
        mov ah, 0x03
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

void dos_aux_putchar(unsigned char c) {
    rt_w = c;
    asm {
        mov dl, [g_rt_w]
        mov ah, 0x04
        int 0x21
    }
}

void dos_printer_putchar(unsigned char c) {
    rt_w = c;
    asm {
        mov dl, [g_rt_w]
        mov ah, 0x05
        int 0x21
    }
}

// ---- Files ----

int dos_create(char *path, int attrs) {
    copy_name(&rt_name[0], path);
    rt_w2 = attrs;
    asm {
        mov cx, [g_rt_w2]
        mov dx, g_rt_name
        mov ah, 0x3C
        int 0x21
        jnc DOS_CREATE_OK
        neg ax
DOS_CREATE_OK:
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_open(char *path, unsigned char mode) {
    copy_name(&rt_name[0], path);
    rt_w2 = mode;
    asm {
        mov dx, g_rt_name
        mov al, [g_rt_w2]
        mov ah, 0x3D
        int 0x21
        jnc DOS_OPEN_OK
        neg ax
DOS_OPEN_OK:
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_close(int handle) {
    rt_w2 = handle;
    asm {
        mov bx, [g_rt_w2]
        mov ah, 0x3E
        int 0x21
        jnc DOS_CLOSE_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_CLOSE_DONE
DOS_CLOSE_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_CLOSE_DONE:
    }
    return rt_w;
}

int dos_read(int handle, unsigned char count) {
    rt_w2 = handle;
    rt_w3 = count;
    asm {
        mov bx, [g_rt_w2]
        mov cx, [g_rt_w3]
        mov dx, g_rt_buf
        mov ah, 0x3F
        int 0x21
        jnc DOS_READ_OK
        neg ax
DOS_READ_OK:
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_write(int handle, unsigned char count) {
    rt_w2 = handle;
    rt_w3 = count;
    asm {
        mov bx, [g_rt_w2]
        mov cx, [g_rt_w3]
        mov dx, g_rt_buf
        mov ah, 0x40
        int 0x21
        jnc DOS_WRITE_OK
        neg ax
DOS_WRITE_OK:
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_delete(char *path) {
    copy_name(&rt_name[0], path);
    asm {
        mov dx, g_rt_name
        mov ah, 0x41
        int 0x21
        jnc DOS_DELETE_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_DELETE_DONE
DOS_DELETE_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_DELETE_DONE:
    }
    return rt_w;
}

int dos_rename(char *oldpath, char *newpath) {
    copy_name(&rt_name[0], oldpath);
    copy_name(&rt_name2[0], newpath);
    asm {
        push di
        mov dx, g_rt_name
        mov di, g_rt_name2
        mov ah, 0x56
        int 0x21
        pop di
        jnc DOS_RENAME_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_RENAME_DONE
DOS_RENAME_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_RENAME_DONE:
    }
    return rt_w;
}

int dos_seek(int handle, int offset, unsigned char method) {
    rt_w2 = handle;
    rt_w3 = offset;
    rt_w4 = method;
    asm {
        mov bx, [g_rt_w2]
        mov dx, [g_rt_w3]
        mov cx, 0
        mov al, [g_rt_w4]
        mov ah, 0x42
        int 0x21
        jnc DOS_SEEK_OK
        neg ax
DOS_SEEK_OK:
        mov [g_rt_w], ax
    }
    return rt_w;
}

long dos_seek_long(int handle, long offset, unsigned char method) {
    long r;
    unsigned int lo;
    unsigned int hi;
    rt_w2 = handle;
    rt_w3 = offset & 0xFFFF;
    rt_w4 = (offset >> 16) & 0xFFFF;
    rt_w5 = method;
    asm {
        mov bx, [g_rt_w2]
        mov dx, [g_rt_w3]
        mov cx, [g_rt_w4]
        mov al, [g_rt_w5]
        mov ah, 0x42
        int 0x21
        jnc DOS_SEEKL_OK
        neg ax
        mov [g_rt_w], ax
        mov ax, 0xFFFF
        mov [g_rt_w2], ax
        jmp DOS_SEEKL_DONE
DOS_SEEKL_OK:
        mov [g_rt_w], ax
        mov [g_rt_w2], dx
DOS_SEEKL_DONE:
    }
    lo = rt_w;
    hi = rt_w2;
    r = hi;
    r = (r << 16) + lo;
    return r;
}

int dos_get_attr(char *path) {
    copy_name(&rt_name[0], path);
    asm {
        mov dx, g_rt_name
        mov ax, 0x4300
        int 0x21
        jnc DOS_GETATTR_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_GETATTR_DONE
DOS_GETATTR_OK:
        mov [g_rt_w], cx
DOS_GETATTR_DONE:
    }
    return rt_w;
}

int dos_set_attr(char *path, int attrs) {
    copy_name(&rt_name[0], path);
    rt_w2 = attrs;
    asm {
        mov cx, [g_rt_w2]
        mov dx, g_rt_name
        mov ax, 0x4301
        int 0x21
        jnc DOS_SETATTR_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_SETATTR_DONE
DOS_SETATTR_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_SETATTR_DONE:
    }
    return rt_w;
}

int dos_get_ftime(int handle) {
    rt_w2 = handle;
    asm {
        mov bx, [g_rt_w2]
        mov ax, 0x5700
        int 0x21
        jnc DOS_GETFT_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_GETFT_DONE
DOS_GETFT_OK:
        mov [g_rt_ftime], cx
        mov [g_rt_fdate], dx
        mov ax, 0
        mov [g_rt_w], ax
DOS_GETFT_DONE:
    }
    return rt_w;
}

int dos_set_ftime(int handle, unsigned int time, unsigned int date) {
    rt_w2 = handle;
    rt_w3 = time;
    rt_w4 = date;
    asm {
        mov bx, [g_rt_w2]
        mov cx, [g_rt_w3]
        mov dx, [g_rt_w4]
        mov ax, 0x5701
        int 0x21
        jnc DOS_SETFT_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_SETFT_DONE
DOS_SETFT_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_SETFT_DONE:
    }
    return rt_w;
}

unsigned int dos_ftime_time() {
    return rt_ftime;
}

unsigned int dos_ftime_date() {
    return rt_fdate;
}

int dos_dup(int handle) {
    rt_w2 = handle;
    asm {
        mov bx, [g_rt_w2]
        mov ah, 0x45
        int 0x21
        jnc DOS_DUP_OK
        neg ax
DOS_DUP_OK:
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_dup2(int handle, int newhandle) {
    rt_w2 = handle;
    rt_w3 = newhandle;
    asm {
        mov bx, [g_rt_w2]
        mov cx, [g_rt_w3]
        mov ah, 0x46
        int 0x21
        jnc DOS_DUP2_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_DUP2_DONE
DOS_DUP2_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_DUP2_DONE:
    }
    return rt_w;
}

int dos_ioctl_get_info(int handle) {
    rt_w2 = handle;
    asm {
        mov bx, [g_rt_w2]
        mov ax, 0x4400
        int 0x21
        jnc DOS_IOCTL_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_IOCTL_DONE
DOS_IOCTL_OK:
        mov [g_rt_ioctl], dx
        mov ax, 0
        mov [g_rt_w], ax
DOS_IOCTL_DONE:
    }
    return rt_w;
}

unsigned int dos_ioctl_info() {
    return rt_ioctl;
}

// ---- Directory search ----

int dos_find_first(char *spec, int attrs) {
    copy_name(&rt_name[0], spec);
    rt_w2 = attrs;
    asm {
        mov dx, g_rt_dta
        mov ah, 0x1A
        int 0x21
        mov cx, [g_rt_w2]
        mov dx, g_rt_name
        mov ax, 0x4E00
        int 0x21
        jnc DOS_FINDF_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_FINDF_DONE
DOS_FINDF_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_FINDF_DONE:
    }
    return rt_w;
}

int dos_find_next() {
    asm {
        mov dx, g_rt_dta
        mov ah, 0x1A
        int 0x21
        mov ah, 0x4F
        int 0x21
        jnc DOS_FINDN_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_FINDN_DONE
DOS_FINDN_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_FINDN_DONE:
    }
    return rt_w;
}

void dos_find_name(char *buf) {
    int i;
    i = 0;
    while (i < 12 && rt_dta[30 + i] != 0) {
        buf[i] = rt_dta[30 + i];
        i = i + 1;
    }
    buf[i] = 0;
}

unsigned char dos_find_attr() {
    return rt_dta[21];
}

unsigned int dos_find_time() {
    unsigned int hi;
    hi = rt_dta[23];
    return rt_dta[22] + (hi << 8);
}

unsigned int dos_find_date() {
    unsigned int hi;
    hi = rt_dta[25];
    return rt_dta[24] + (hi << 8);
}

long dos_find_size() {
    long r;
    unsigned int lo;
    unsigned int hi;
    lo = rt_dta[27];
    lo = rt_dta[26] + (lo << 8);
    hi = rt_dta[29];
    hi = rt_dta[28] + (hi << 8);
    r = hi;
    r = (r << 16) + lo;
    return r;
}

// ---- Directories and drives ----

int dos_dir_call(char *path, int ax) {
    copy_name(&rt_name[0], path);
    rt_w2 = ax;
    asm {
        mov dx, g_rt_name
        mov ax, [g_rt_w2]
        int 0x21
        jnc DOS_DIR_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_DIR_DONE
DOS_DIR_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_DIR_DONE:
    }
    return rt_w;
}

int dos_mkdir(char *path) {
    return dos_dir_call(path, 0x3900);
}

int dos_rmdir(char *path) {
    return dos_dir_call(path, 0x3A00);
}

int dos_chdir(char *path) {
    return dos_dir_call(path, 0x3B00);
}

int dos_getcwd(unsigned char drive, char *buf) {
    int i;
    rt_w2 = drive;
    asm {
        push si
        mov dl, [g_rt_w2]
        mov si, g_rt_cwd
        mov ah, 0x47
        int 0x21
        pop si
        jnc DOS_GETCWD_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_GETCWD_DONE
DOS_GETCWD_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_GETCWD_DONE:
    }
    if (rt_w != 0) {
        buf[0] = 0;
        return rt_w;
    }
    i = 0;
    while (i < 63 && rt_cwd[i] != 0) {
        buf[i] = rt_cwd[i];
        i = i + 1;
    }
    buf[i] = 0;
    return 0;
}

unsigned char dos_get_drive() {
    asm {
        mov ah, 0x19
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_set_drive(unsigned char drive) {
    rt_w2 = drive;
    asm {
        mov dl, [g_rt_w2]
        mov ah, 0x0E
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

void dos_disk_reset() {
    asm {
        mov ah, 0x0D
        int 0x21
    }
}

int dos_disk_free(unsigned char drive) {
    rt_w2 = drive;
    asm {
        mov dl, [g_rt_w2]
        mov ah, 0x36
        int 0x21
        cmp ax, 0xFFFF
        je DOS_DFREE_BAD
        mov [g_rt_disk], ax
        mov [g_rt_disk+2], bx
        mov [g_rt_disk+4], cx
        mov [g_rt_disk+6], dx
        mov ax, 0
        mov [g_rt_w], ax
        jmp DOS_DFREE_DONE
DOS_DFREE_BAD:
        mov ax, 0xFFF1
        mov [g_rt_w], ax
DOS_DFREE_DONE:
    }
    return rt_w;
}

unsigned int dos_disk_sectors_per_cluster() {
    return rt_disk[0];
}

unsigned int dos_disk_free_clusters() {
    return rt_disk[1];
}

unsigned int dos_disk_bytes_per_sector() {
    return rt_disk[2];
}

unsigned int dos_disk_total_clusters() {
    return rt_disk[3];
}

// ---- Date and time ----

int dos_date_year() {
    asm {
        mov ah, 0x2A
        int 0x21
        mov [g_rt_w], cx
    }
    return rt_w;
}

unsigned char dos_date_month() {
    asm {
        mov ah, 0x2A
        int 0x21
        mov al, dh
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_date_day() {
    asm {
        mov ah, 0x2A
        int 0x21
        mov al, dl
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_date_weekday() {
    asm {
        mov ah, 0x2A
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_time_hour() {
    asm {
        mov ah, 0x2C
        int 0x21
        mov al, ch
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_time_minute() {
    asm {
        mov ah, 0x2C
        int 0x21
        mov al, cl
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_time_second() {
    asm {
        mov ah, 0x2C
        int 0x21
        mov al, dh
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_time_hundredths() {
    asm {
        mov ah, 0x2C
        int 0x21
        mov al, dl
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_set_date(int year, unsigned char month, unsigned char day) {
    rt_w2 = year;
    rt_w3 = month;
    rt_w4 = day;
    asm {
        mov cx, [g_rt_w2]
        mov dh, [g_rt_w3]
        mov dl, [g_rt_w4]
        mov ah, 0x2B
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w == 0 ? 0 : -1;
}

int dos_set_time(unsigned char hour, unsigned char minute, unsigned char second, unsigned char hundredths) {
    rt_w2 = hour;
    rt_w3 = minute;
    rt_w4 = second;
    rt_w5 = hundredths;
    asm {
        mov ch, [g_rt_w2]
        mov cl, [g_rt_w3]
        mov dh, [g_rt_w4]
        mov dl, [g_rt_w5]
        mov ah, 0x2D
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w == 0 ? 0 : -1;
}

// ---- System ----

unsigned char dos_version_major() {
    asm {
        mov ax, 0x3000
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_version_minor() {
    asm {
        mov ax, 0x3000
        int 0x21
        mov al, ah
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_get_break() {
    asm {
        mov ax, 0x3300
        int 0x21
        mov al, dl
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

void dos_set_break(unsigned char on) {
    rt_w2 = on != 0;
    asm {
        mov dl, [g_rt_w2]
        mov ax, 0x3301
        int 0x21
    }
}

unsigned char dos_get_verify() {
    asm {
        mov ah, 0x54
        int 0x21
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

void dos_set_verify(unsigned char on) {
    rt_w2 = on != 0;
    asm {
        mov al, [g_rt_w2]
        mov dl, 0
        mov ah, 0x2E
        int 0x21
    }
}

void dos_get_vector(unsigned char n) {
    rt_w2 = n;
    asm {
        push es
        mov al, [g_rt_w2]
        mov ah, 0x35
        int 0x21
        mov [g_rt_vec_seg], es
        mov [g_rt_vec_off], bx
        pop es
    }
}

unsigned int dos_vector_segment() {
    return rt_vec_seg;
}

unsigned int dos_vector_offset() {
    return rt_vec_off;
}

void dos_set_vector(unsigned char n, unsigned int seg, unsigned int off) {
    rt_w2 = n;
    rt_w3 = seg;
    rt_w4 = off;
    asm {
        push ds
        mov al, [g_rt_w2]
        mov dx, [g_rt_w4]
        mov bx, [g_rt_w3]
        mov ds, bx
        mov ah, 0x25
        int 0x21
        pop ds
    }
}

// ---- Process ----

void dos_exit(unsigned char code) {
    rt_w = 0x4C00 + code;
    asm {
        mov ax, [g_rt_w]
        int 0x21
    }
}

unsigned char dos_cmdline_len() {
    asm {
        mov al, [0x80]
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

unsigned char dos_cmdline_char(unsigned char i) {
    rt_w2 = i;
    asm {
        mov bx, [g_rt_w2]
        mov al, [bx+0x81]
        mov ah, 0
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_exec(char *path, char *args) {
    int i;
    int n;
    unsigned int seg;
    dos_shrink_program();
    copy_name(&rt_name[0], path);
    n = 0;
    if (args[0] != 0) {
        rt_exec_tail[1] = ' ';
        n = 1;
    }
    i = 0;
    while (args[i] != 0 && n < 126) {
        rt_exec_tail[n + 1] = args[i];
        n = n + 1;
        i = i + 1;
    }
    rt_exec_tail[0] = n;
    rt_exec_tail[n + 1] = 13;
    seg = dos_cs();
    rt_exec_block[0] = 0;
    rt_exec_block[1] = (unsigned int)&rt_exec_tail[0];
    rt_exec_block[2] = seg;
    rt_exec_block[3] = (unsigned int)&rt_exec_fcb[0];
    rt_exec_block[4] = seg;
    rt_exec_block[5] = (unsigned int)&rt_exec_fcb[20];
    rt_exec_block[6] = seg;
    asm {
        push bp
        push si
        push di
        push ds
        push es
        mov cs:[g_rt_exec_sp], sp
        push ds
        pop es
        mov bx, g_rt_exec_block
        mov dx, g_rt_name
        mov ax, 0x4B00
        int 0x21
        cli
        mov bx, cs
        mov ss, bx
        mov sp, cs:[g_rt_exec_sp]
        sti
        pop es
        pop ds
        pop di
        pop si
        pop bp
        jnc DOS_EXEC_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_EXEC_DONE
DOS_EXEC_OK:
        mov ah, 0x4D
        int 0x21
        mov [g_rt_w2], ax
        mov ax, 0
        mov [g_rt_w], ax
DOS_EXEC_DONE:
    }
    if (rt_w == 0) {
        rt_exec_code = rt_w2 & 255;
        rt_exec_type = (rt_w2 >> 8) & 255;
    }
    return rt_w;
}

unsigned char dos_exec_exit_code() {
    return rt_exec_code;
}

unsigned char dos_exec_exit_type() {
    return rt_exec_type;
}

// ---- Memory ----

unsigned int dos_cs() {
    asm {
        mov ax, cs
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_shrink_program() {
    asm {
        push es
        mov ax, cs
        mov es, ax
        mov bx, 0x1000
        mov ah, 0x4A
        int 0x21
        pop es
        jnc DOS_SHRINK_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_SHRINK_DONE
DOS_SHRINK_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_SHRINK_DONE:
    }
    return rt_w;
}

unsigned int dos_alloc(unsigned int paragraphs) {
    dos_shrink_program();
    rt_w2 = paragraphs;
    rt_mem_err = 0;
    asm {
        mov bx, [g_rt_w2]
        mov ah, 0x48
        int 0x21
        jnc DOS_ALLOC_OK
        mov [g_rt_mem_err], ax
        mov [g_rt_mem_largest], bx
        mov ax, 0
DOS_ALLOC_OK:
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_free(unsigned int seg) {
    rt_w2 = seg;
    asm {
        push es
        mov ax, [g_rt_w2]
        mov es, ax
        mov ah, 0x49
        int 0x21
        pop es
        jnc DOS_FREE_OK
        neg ax
        mov [g_rt_w], ax
        jmp DOS_FREE_DONE
DOS_FREE_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_FREE_DONE:
    }
    return rt_w;
}

int dos_resize(unsigned int seg, unsigned int paragraphs) {
    rt_w2 = seg;
    rt_w3 = paragraphs;
    asm {
        push es
        mov ax, [g_rt_w2]
        mov es, ax
        mov bx, [g_rt_w3]
        mov ah, 0x4A
        int 0x21
        pop es
        jnc DOS_RESIZE_OK
        mov [g_rt_mem_largest], bx
        neg ax
        mov [g_rt_w], ax
        jmp DOS_RESIZE_DONE
DOS_RESIZE_OK:
        mov ax, 0
        mov [g_rt_w], ax
DOS_RESIZE_DONE:
    }
    return rt_w;
}

int dos_mem_error() {
    return rt_mem_err;
}

unsigned int dos_mem_largest() {
    return rt_mem_largest;
}

unsigned char dos_far_peek(unsigned int seg, unsigned int off) {
    rt_w2 = seg;
    rt_w3 = off;
    asm {
        push es
        mov ax, [g_rt_w2]
        mov es, ax
        mov bx, [g_rt_w3]
        mov al, es:[bx]
        mov ah, 0
        mov [g_rt_w], ax
        pop es
    }
    return rt_w;
}

unsigned int dos_far_peekw(unsigned int seg, unsigned int off) {
    rt_w2 = seg;
    rt_w3 = off;
    asm {
        push es
        mov ax, [g_rt_w2]
        mov es, ax
        mov bx, [g_rt_w3]
        mov ax, es:[bx]
        mov [g_rt_w], ax
        pop es
    }
    return rt_w;
}

void dos_far_poke(unsigned int seg, unsigned int off, unsigned char value) {
    rt_w2 = seg;
    rt_w3 = off;
    rt_w4 = value;
    asm {
        push es
        mov ax, [g_rt_w2]
        mov es, ax
        mov bx, [g_rt_w3]
        mov al, [g_rt_w4]
        mov es:[bx], al
        pop es
    }
}

void dos_far_pokew(unsigned int seg, unsigned int off, unsigned int value) {
    rt_w2 = seg;
    rt_w3 = off;
    rt_w4 = value;
    asm {
        push es
        mov ax, [g_rt_w2]
        mov es, ax
        mov bx, [g_rt_w3]
        mov ax, [g_rt_w4]
        mov es:[bx], ax
        pop es
    }
}

void dos_far_read(char *dst, unsigned int seg, unsigned int off, unsigned int count) {
    rt_w2 = (int)dst;
    rt_w3 = seg;
    rt_w4 = off;
    rt_w5 = count;
    asm {
        push si
        push di
        push ds
        push es
        push ds
        pop es
        mov di, [g_rt_w2]
        mov cx, [g_rt_w5]
        mov si, [g_rt_w4]
        mov ax, [g_rt_w3]
        mov ds, ax
        cld
        rep movsb
        pop es
        pop ds
        pop di
        pop si
    }
}

void dos_far_write(unsigned int seg, unsigned int off, char *src, unsigned int count) {
    rt_w2 = seg;
    rt_w3 = off;
    rt_w4 = (int)src;
    rt_w5 = count;
    asm {
        push si
        push di
        push es
        mov ax, [g_rt_w2]
        mov es, ax
        mov di, [g_rt_w3]
        mov si, [g_rt_w4]
        mov cx, [g_rt_w5]
        cld
        rep movsb
        pop es
        pop di
        pop si
    }
}

// ---- Environment ----

unsigned int dos_env_segment() {
    asm {
        mov ax, [0x2C]
        mov [g_rt_w], ax
    }
    return rt_w;
}

int dos_getenv(char *name, char *buf, int maxlen) {
    unsigned int seg;
    unsigned int off;
    unsigned int p;
    int i;
    int j;
    seg = dos_env_segment();
    if (seg == 0) return -1;
    off = 0;
    while (dos_far_peek(seg, off) != 0) {
        i = 0;
        while (name[i] != 0 && dos_far_peek(seg, off + i) == name[i]) {
            i = i + 1;
        }
        if (name[i] == 0 && dos_far_peek(seg, off + i) == '=') {
            p = off + i + 1;
            j = 0;
            while (j < maxlen && dos_far_peek(seg, p + j) != 0) {
                buf[j] = dos_far_peek(seg, p + j);
                j = j + 1;
            }
            buf[j] = 0;
            return j;
        }
        while (dos_far_peek(seg, off) != 0) {
            off = off + 1;
        }
        off = off + 1;
    }
    return -1;
}
