// EXPECT: 1
// Segment registers and overrides: MOV to/from segment registers (register and memory),
// PUSH/POP of a segment register, an ES: override reaching another segment (both spellings),
// LDS/LES loading a far pointer, XCHG and XLAT. ES=0x0800 puts ES:0x10 at linear 0x8010.
int r[8];
int farptr[2] = {0x1234, 0x0800};
char table[4] = {11, 22, 33, 44};
int segword = 0x0800;

int main() {
#if defined(__8086__)
    asm {
        mov ax, 0x0800
        mov es, ax
        mov word es:[0x10], 0x5a5a
        mov byte [es:0x12], 0x77
        mov ax, [0x8010]
        mov [g_r], ax
        mov al, [0x8012]
        mov ah, 0
        mov [g_r+2], ax
        mov ax, es
        mov [g_r+4], ax
        push es
        pop ds
        mov ax, [0x10]
        push ss
        pop ds
        mov [g_r+6], ax
        les di, [g_farptr]
        mov [g_r+8], di
        mov [g_r+10], es
        mov es, [g_segword]
        mov ax, es:[0x10]
        xor bx, bx
        mov es, bx
        mov [g_r+12], ax
        mov bx, g_table
        mov al, 2
        xlat
        mov cx, 1
        mov dx, 2
        xchg cx, dx
        xchg ax, dx
        mov [g_r+14], ax
        push ds
        lds si, [g_farptr]
        mov ax, ds
        pop ds
        add [g_r+14], si
        cmp ax, 0x0800
        je x_ok
        mov word [g_r+14], 0
    x_ok:
    }
#endif
    if (r[0] != 0x5a5a) return 10;
    if (r[1] != 0x77) return 11;
    if (r[2] != 0x0800) return 12;
    if (r[3] != 0x5a5a) return 13;
    if (r[4] != 0x1234 || r[5] != 0x0800) return 14;
    if (r[6] != 0x5a5a) return 15;
    if (r[7] != 1 + 0x1234) return 16;
    return 1;
}
