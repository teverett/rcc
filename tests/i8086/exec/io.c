// EXPECT: 1
// IN/OUT with an immediate port and through DX, byte and word, against the PC's CMOS RAM
// (index port 0x70, data port 0x71; byte 0x40 is general-purpose NVRAM).
int r[2];

int main() {
#if defined(__8086__)
    asm {
        mov al, 0x40
        out 0x70, al
        mov al, 0xa5
        out 0x71, al
        mov al, 0x40
        out 0x70, al
        in al, 0x71
        mov ah, 0
        mov [g_r], ax
        mov dx, 0x70
        mov al, 0x41
        out dx, al
        mov dx, 0x71
        mov al, 0x3c
        out dx, al
        mov dx, 0x70
        mov al, 0x41
        out dx, al
        mov dx, 0x71
        in al, dx
        mov ah, 0
        mov [g_r+2], ax
    }
#endif
    if (r[0] != 0xa5) return 10;
    if (r[1] != 0x3c) return 11;
    return 1;
}
