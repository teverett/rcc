// A stand-in for PS/2 ABIOS firmware, built from the same manual as src/rt/abios/ (IBM
// "PS/2 and PC BIOS Interface Technical Reference", May 1988), so abios.c's
// initialization and transfer convention can run under DOSBox-X, which has no ABIOS.
//
// mock_install() hooks INT 15h: AH=04h copies mock_sp (System Parameters Table) and
// AH=05h copies mock_it (Initialization Table) to ES:DI, recording the RAM extension
// header (DS:0) the caller passed. Every Initialization Table entry's init routine is
// MOCK_INIT: for each Logical ID it writes the Logical ID into word 0 of that ID's Device
// Block and 1234h into word 0 of its Function Transfer Table (both found through the
// Common Data Area at DS:lid*8), stores two physical-address data pointers (400h and
// E0000h) when the first Logical ID is 2, and fails (AL = 1) when the first Logical ID
// equals mock_fail_lid. The Common Start Routine is MOCK_START: it copies the first
// 128 bytes of the Request Block to mock_rb_seen, then, if the Request Block's Logical ID
// has a non-null Device Block in the Common Data Area, records that Device Block's word 0
// in mock_db_lid, writes 5Ah through the far pointer at Request Block offset
// mock_poke_at (when that offset is nonzero and the pointer isn't 0:0), copies mock_reply over Request Block bytes 10h-3Fh and
// stores mock_rc as the Return Code; otherwise it returns C000h.

int mock_sp[16];
int mock_it[384];
int mock_entries;
int mock_old15[2];
int mock_ramext[2];
int mock_init_calls;
int mock_init_cx[16];
int mock_init_dx[16];
int mock_init_ds[16];
int mock_fail_lid;
int mock_start_calls;
int mock_anchor;
int mock_db_lid;
int mock_poke_at;
int mock_rc;
int mock_reply_len;
unsigned char mock_reply[48];
unsigned char mock_rb_seen[128];
int mock_tmp;
int mock_tmp2;

void mock_hooks() {
    asm {
        jmp MOCK_HOOKS_END
MOCK_I15:
        cmp ah, 4
        je MOCK_I15_SP
        cmp ah, 5
        je MOCK_I15_IT
        jmp far [cs:g_mock_old15]
MOCK_I15_SP:
        push cx
        push si
        push ds
        mov cx, [0]
        mov [cs:g_mock_ramext], cx
        mov cx, [2]
        mov [cs:g_mock_ramext+2], cx
        push cs
        pop ds
        mov si, g_mock_sp
        mov cx, 32
        jmp MOCK_I15_COPY
MOCK_I15_IT:
        push cx
        push si
        push ds
        push cs
        pop ds
        mov si, g_mock_it
        mov cx, [g_mock_entries]
        mov ax, cx
        add cx, cx
        add cx, ax
        shl cx, 1
        shl cx, 1
        shl cx, 1
MOCK_I15_COPY:
        cld
        push di
        rep movsb
        pop di
        pop ds
        pop si
        pop cx
        mov ah, 0
        clc
        sti
        retf 2

MOCK_INIT:
        push bx
        push cx
        push dx
        push si
        push di
        push es
        mov bx, [cs:g_mock_init_calls]
        shl bx, 1
        mov [cs:bx+g_mock_init_cx], cx
        mov [cs:bx+g_mock_init_dx], dx
        mov [cs:bx+g_mock_init_ds], ds
        inc word [cs:g_mock_init_calls]
        mov si, dx
MOCK_INIT_LOOP:
        mov bx, dx
        shl bx, 1
        shl bx, 1
        shl bx, 1
        les di, [bx]
        mov ax, es
        or ax, di
        jz MOCK_INIT_NODB
        mov [es:di], dx
MOCK_INIT_NODB:
        les di, [bx+4]
        mov ax, es
        or ax, di
        jz MOCK_INIT_NOFTT
        mov word [es:di], 0x1234
MOCK_INIT_NOFTT:
        inc dx
        loop MOCK_INIT_LOOP
        cmp si, 2
        jne MOCK_INIT_RET
        mov bx, [0]
        mov word [bx], 0x0100
        mov word [bx+2], 0x0400
        mov word [bx+4], 0
        mov word [bx-6], 0xFFFF
        mov word [bx-4], 0
        mov word [bx-2], 0x000E
        mov word [bx+6], 2
MOCK_INIT_RET:
        mov ax, 0
        cmp si, [cs:g_mock_fail_lid]
        jne MOCK_INIT_OK
        mov ax, 1
MOCK_INIT_OK:
        pop es
        pop di
        pop si
        pop dx
        pop cx
        pop bx
        retf

MOCK_START:
        push bp
        mov bp, sp
        push ax
        push bx
        push cx
        push si
        push di
        push ds
        push es
        inc word [cs:g_mock_start_calls]
        mov ax, [bp+18]
        mov [cs:g_mock_anchor], ax
        lds si, [bp+14]
        push cs
        pop es
        mov di, g_mock_rb_seen
        mov cx, 128
        cld
        rep movsb
        lds si, [bp+14]
        mov bx, [si+2]
        shl bx, 1
        shl bx, 1
        shl bx, 1
        mov es, [bp+18]
        les di, [es:bx]
        mov ax, es
        or ax, di
        jz MOCK_START_NULL
        mov ax, [es:di]
        mov [cs:g_mock_db_lid], ax
        mov bx, [cs:g_mock_poke_at]
        or bx, bx
        jz MOCK_START_NOPOKE
        les di, [bx+si]
        mov ax, es
        or ax, di
        jz MOCK_START_NOPOKE
        mov byte [es:di], 0x5A
MOCK_START_NOPOKE:
        push ds
        pop es
        mov di, si
        add di, 16
        push cs
        pop ds
        mov si, g_mock_reply
        mov cx, [g_mock_reply_len]
        rep movsb
        lds si, [bp+14]
        mov ax, [cs:g_mock_rc]
        mov [si+12], ax
        jmp MOCK_START_DONE
MOCK_START_NULL:
        mov word [si+12], 0xC000
MOCK_START_DONE:
        pop es
        pop ds
        pop di
        pop si
        pop cx
        pop bx
        pop ax
        pop bp
        retf
MOCK_HOOKS_END:
    }
}

int mock_cs() {
    asm {
        push cs
        pop ax
        mov [g_mock_tmp], ax
    }
    return mock_tmp;
}

int mock_init_routine() {
    asm {
        mov ax, MOCK_INIT
        mov [g_mock_tmp], ax
    }
    return mock_tmp;
}

// Appends an Initialization Table entry whose init routine is MOCK_INIT.
void mock_entry(int deviceId, int numLids, int devBlockLen, int rbLen, int fttLen, int dpLen) {
    int base;
    base = mock_entries * 12;
    mock_it[base + 0] = deviceId;
    mock_it[base + 1] = numLids;
    mock_it[base + 2] = devBlockLen;
    mock_it[base + 3] = mock_init_routine();
    mock_it[base + 4] = mock_cs();
    mock_it[base + 5] = rbLen;
    mock_it[base + 6] = fttLen;
    mock_it[base + 7] = dpLen;
    mock_entries = mock_entries + 1;
}

void mock_install() {
    int i;
    asm {
        mov ax, MOCK_START
        mov [g_mock_tmp], ax
    }
    mock_sp[0] = mock_tmp;
    mock_sp[1] = mock_cs();
    i = 2;
    while (i < 15) {
        mock_sp[i] = 0;
        i = i + 1;
    }
    mock_sp[15] = mock_entries;
    mock_reply_len = 48;
    asm {
        push es
        mov ax, 0x3515
        int 0x21
        mov [g_mock_old15], bx
        mov [g_mock_old15+2], es
        pop es
        mov dx, MOCK_I15
        mov ax, 0x2515
        int 0x21
    }
}

void mock_uninstall() {
    asm {
        push ds
        mov dx, [g_mock_old15]
        mov ax, [g_mock_old15+2]
        mov ds, ax
        mov ax, 0x2515
        int 0x21
        pop ds
    }
}

unsigned int mock_seen_word(int offset) {
    unsigned int lo;
    unsigned int hi;
    lo = mock_rb_seen[offset];
    hi = mock_rb_seen[offset + 1];
    return lo + (hi << 8);
}

void mock_reply_word(int offset, int value) {
    mock_reply[offset - 16] = value & 255;
    mock_reply[offset - 15] = (value >> 8) & 255;
}

// Results go into msdos.lib's I/O buffer, one byte per check (1 = pass), and are
// written to RESULT.BIN by mock_finish().
int mock_nresults;

void mock_check(int ok) {
    dos_buf_set(mock_nresults, ok != 0);
    mock_nresults = mock_nresults + 1;
}

void mock_finish() {
    int h;
    mock_uninstall();
    h = dos_create("RESULT.BIN", 0);
    dos_write(h, mock_nresults);
    dos_close(h);
}
