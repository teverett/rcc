// EXPECT: 1
// DAA/DAS/AAA/AAS/AAM/AAD decimal adjustments and CBW/CWD sign extension.
int r[8];

int main() {
#if defined(__8086__)
    asm {
        mov al, 0x38
        add al, 0x45
        daa
        mov ah, 0
        mov [g_r], ax
        mov al, 0x52
        sub al, 0x27
        das
        mov ah, 0
        mov [g_r+2], ax
        mov ax, 0x0009
        add al, 5
        aaa
        mov [g_r+4], ax
        mov ax, 0x0103
        sub al, 5
        aas
        mov [g_r+6], ax
        mov al, 7
        mov bl, 9
        mul bl
        aam
        mov [g_r+8], ax
        mov ax, 0x0605
        aad
        mov [g_r+10], ax
        mov al, 0x80
        cbw
        mov [g_r+12], ax
        mov ax, 0x8000
        cwd
        mov [g_r+14], dx
    }
#endif
    if (r[0] != 0x83) return 10;
    if (r[1] != 0x25) return 11;
    if (r[2] != 0x0104) return 12;
    if (r[3] != 0x0008) return 13;
    if (r[4] != 0x0603) return 14;
    if (r[5] != 65) return 15;
    if (r[6] != -128) return 16;
    if (r[7] != -1) return 17;
    return 1;
}
