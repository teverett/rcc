// EXPECT: 1
// Every shift and rotate by 1 and by CL, on byte and word registers and memory, including
// the carry flag rotating through RCL/RCR.
int r[10];
int w = 0x1234;
unsigned char b = 0x81;

int main() {
#if defined(__8086__)
    asm {
        mov ax, 0x8001
        rol ax, 1
        mov [g_r], ax
        mov ax, 0x8001
        ror ax, 1
        mov [g_r+2], ax
        mov ax, 0x4000
        stc
        rcl ax, 1
        mov [g_r+4], ax
        mov ax, 0x0002
        stc
        rcr ax, 1
        mov [g_r+6], ax
        mov cl, 4
        mov ax, 0x0f0f
        shl ax, cl
        mov [g_r+8], ax
        mov ax, -64
        sar ax, cl
        mov [g_r+10], ax
        mov ax, 0xff00
        shr ax, cl
        mov [g_r+12], ax
        sal word [g_w], 1
        mov cl, 3
        rol byte [g_b], cl
        mov dl, 0x81
        sar dl, 1
        mov dh, 0
        mov [g_r+14], dx
    }
#endif
    if (r[0] != 0x0003) return 10;
    if (r[1] != (int)0xc000) return 11;
    if (r[2] != (int)0x8001) return 12;
    if (r[3] != (int)0x8001) return 13;
    if (r[4] != (int)0xf0f0) return 14;
    if (r[5] != -4) return 15;
    if (r[6] != 0x0ff0) return 16;
    if (w != 0x2468) return 17;
    if (b != 0x0c) return 18;
    if (r[7] != 0xc0) return 19;
    return 1;
}
