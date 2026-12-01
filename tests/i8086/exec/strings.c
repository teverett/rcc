// EXPECT: 1
// REP MOVSB/STOSW, REPE CMPSB, REPNE SCASB, LODSB/LODSW and the direction flag (STD walks the
// strings downward). ES is 0, the same segment as DS, as the entry stub sets it.
char src[8] = {1, 2, 3, 4, 5, 6, 7, 8};
char dst[8];
int fill[4];
char other[8] = {1, 2, 3, 9, 5, 6, 7, 8};
int r[6];

int main() {
#if defined(__8086__)
    asm {
        cld
        mov si, g_src
        mov di, g_dst
        mov cx, 8
        rep movsb
        mov di, g_fill
        mov ax, 0xbeef
        mov cx, 4
        rep stosw
        mov si, g_src
        mov di, g_other
        mov cx, 8
        repe cmpsb
        mov [g_r], cx
        mov di, g_src
        mov al, 6
        mov cx, 8
        repne scasb
        mov [g_r+2], cx
        mov si, g_src+7
        std
        lodsb
        mov ah, 0
        mov [g_r+4], ax
        lodsb
        mov [g_r+6], si
        cld
        mov si, g_src
        lodsw
        mov [g_r+8], ax
        mov si, g_src
        mov di, g_dst
        movsw
        cmpsw
        mov [g_r+10], si
    }
#endif
    int i;
    for (i = 0; i < 8; i++) {
        if (dst[i] != src[i]) return 10;
    }
    for (i = 0; i < 4; i++) {
        if (fill[i] != (int)0xbeef) return 11;
    }
    if (r[0] != 4) return 12;
    if (r[1] != 2) return 13;
    if (r[2] != 8) return 14;
    if (r[3] != (int)&src[5]) return 15;
    if (r[4] != 0x0201) return 16;
    if (r[5] != (int)&src[4]) return 17;
    return 1;
}
