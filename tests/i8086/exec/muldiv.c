// EXPECT: 1
// MUL/IMUL/DIV/IDIV in their byte (AX = AL * r/m8, AL:AH = AX / r/m8) and word (DX:AX)
// forms, with signed operands rounding toward zero.
int r[10];
int m = 7;
unsigned char mb = 9;

int main() {
#if defined(__8086__)
    asm {
        mov al, 200
        mov bl, 3
        mul bl
        mov [g_r], ax
        mov al, -5
        mov bl, 7
        imul bl
        mov [g_r+2], ax
        mov ax, 1000
        mov bl, 7
        div bl
        mov [g_r+4], ax
        mov ax, -1000
        cwd
        mov cx, 7
        idiv cx
        mov [g_r+6], ax
        mov [g_r+8], dx
        mov ax, 3000
        mul word [g_m]
        mov [g_r+10], ax
        mov [g_r+12], dx
        mov ax, 0xffff
        mov cx, 0xffff
        mul cx
        mov [g_r+14], dx
        mov ax, 100
        div byte [g_mb]
        mov [g_r+16], ax
        mov ax, -300
        imul word [g_m]
        mov [g_r+18], ax
    }
#endif
    if (r[0] != 600) return 10;
    if (r[1] != -35) return 11;
    if (r[2] != (6 * 256 + 142)) return 12;
    if (r[3] != -142 || r[4] != -6) return 13;
    if (r[5] != 21000 || r[6] != 0) return 14;
    if (r[7] != -2) return 15;
    if (r[8] != (1 * 256 + 11)) return 16;
    if (r[9] != -2100) return 17;
    return 1;
}
