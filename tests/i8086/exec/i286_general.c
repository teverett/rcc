// EXPECT: 1
// TARGET: i286
// The 80286's general additions: PUSH of an immediate (both sizes), PUSHA/POPA, IMUL by an
// immediate (two- and three-operand), shifts and rotates by an immediate count, ENTER/LEAVE,
// BOUND with an index inside its bounds, and OUTSB/INSB against CMOS RAM byte 0x42.
int r[8];
int bounds[2] = {0, 9};
char out[1] = {0x5e};
char in[1];

int main() {
#if defined(__80286__)
    asm {
        push 5
        push 0x1234
        pop ax
        pop bx
        add ax, bx
        mov [g_r], ax
        mov ax, 1
        mov cx, 2
        mov dx, 3
        mov bx, 4
        mov si, 6
        mov di, 7
        pusha
        xor ax, ax
        xor cx, cx
        xor si, si
        popa
        add ax, cx
        add ax, si
        mov [g_r+2], ax
        mov cx, 9
        imul cx, 300
        imul dx, cx, -3
        mov [g_r+4], dx
        mov ax, 1
        shl ax, 10
        mov bl, 0x81
        rol bl, 4
        mov bh, 0
        add ax, bx
        mov [g_r+6], ax
        mov si, sp
        enter 6, 0
        mov word [bp-2], 77
        mov ax, [bp-2]
        leave
        sub si, sp
        add ax, si
        mov [g_r+8], ax
        mov ax, 4
        bound ax, [g_bounds]
        mov al, 0x42
        out 0x70, al
        mov dx, 0x71
        mov si, g_out
        cld
        outsb
        mov al, 0x42
        out 0x70, al
        mov di, g_in
        insb
        mov al, [g_in]
        mov ah, 0
        mov [g_r+10], ax
    }
#endif
    if (r[0] != 0x1239) return 10;
    if (r[1] != 1 + 2 + 6) return 11;
    if (r[2] != -8100) return 12;
    if (r[3] != 1024 + 0x18) return 13;
    if (r[4] != 77) return 14;
    if (r[5] != 0x5e) return 15;
    return 1;
}
