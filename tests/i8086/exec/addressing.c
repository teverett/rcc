// EXPECT: 1
// Every effective-address shape reads and writes the right word or byte: base, index,
// base+index, with no, 8-bit and 16-bit displacements, a direct address, [bp+...] (which
// addresses the stack segment - the same segment here), and byte registers.
int buf[8] = {10, 20, 30, 40, 50, 60, 70, 80};
int r[10];

int main() {
#if defined(__8086__)
    asm {
        mov bx, g_buf
        mov si, 4
        mov di, 6
        mov ax, [bx+si]
        mov [g_r], ax
        mov ax, [bx+di+2]
        mov [g_r+2], ax
        mov ax, [si+g_buf]
        mov [g_r+4], ax
        mov ax, [di]
        mov ax, [bx]
        mov [g_r+6], ax
        push bp
        mov bp, g_buf
        mov ax, [bp+si]
        mov cx, [bp+di+4]
        mov dx, [bp]
        pop bp
        mov [g_r+8], ax
        mov [g_r+10], cx
        mov [g_r+12], dx
        mov al, [bx+2]
        mov ah, 0x7f
        mov [g_r+14], ax
        mov word [bx+di+0x0], 1234
        mov byte [g_buf+15], 0x12
        mov dl, 5
        mov dh, dl
        mov [g_r+16], dx
    }
#endif
    if (r[0] != 30) return 10;
    if (r[1] != 50) return 11;
    if (r[2] != 30) return 12;
    if (r[3] != 10) return 13;
    if (r[4] != 30) return 14;
    if (r[5] != 60) return 15;
    if (r[6] != 10) return 16;
    if (r[7] != 0x7f14) return 17;
    if (buf[3] != 1234) return 18;
    if (buf[7] != 0x1250) return 19;
    if (r[8] != 0x0505) return 20;
    return 1;
}
