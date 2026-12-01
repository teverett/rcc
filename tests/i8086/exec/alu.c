// EXPECT: 1
// ADD/ADC/SUB/SBB carry chains, CMP with signed and unsigned conditional jumps, AND/OR/XOR/
// TEST, INC/DEC (which leave CF alone), NEG and NOT, on registers and memory.
unsigned int lo;
unsigned int hi;
int flags;
int w;
unsigned char b;
int r[6];

int main() {
#if defined(__8086__)
    asm {
        mov ax, 0xffff
        mov dx, 1
        add ax, 1
        adc dx, 0
        mov [g_lo], ax
        mov [g_hi], dx
        mov ax, 0
        mov dx, 2
        sub ax, 1
        sbb dx, 0
        mov [g_r], ax
        mov [g_r+2], dx
        xor cx, cx
        mov ax, -5
        cmp ax, 3
        jl x_lt
        or cx, 0x100
    x_lt:
        cmp ax, 3
        jb x_below
        or cx, 1
    x_below:
        cmp ax, 3
        ja x_above
        or cx, 0x200
    x_above:
        mov bx, 7
        test bx, 8
        jz x_zero
        or cx, 0x400
    x_zero:
        stc
        inc bx
        jnc x_nocarry
        or cx, 2
    x_nocarry:
        mov [g_flags], cx
        mov word [g_w], 0x0ff0
        and word [g_w], 0x3c3c
        or word [g_w], 1
        xor word [g_w], 0x8000
        mov byte [g_b], 200
        add byte [g_b], 100
        mov ax, 5
        neg ax
        mov [g_r+4], ax
        mov ax, 0x00ff
        not ax
        mov [g_r+6], ax
        mov si, 10
        dec si
        dec word [g_r+6]
        mov [g_r+8], si
    }
#endif
    if (lo != 0 || hi != 2) return 10;
    if (r[0] != -1 || r[1] != 1) return 11;
    if (flags != 3) return 12;
    if (w != (0x0c30 | 1 | 0x8000) - 0x10000) return 13;
    if (b != 44) return 14;
    if (r[2] != -5) return 15;
    if (r[3] != (int)0xff00 - 1) return 16;
    if (r[4] != 9) return 17;
    return 1;
}
