// EXPECT: 7
// The 65C02's (zp) addressing and STZ abs/abs,X next to the NMOS (zp),Y, (zp,X), abs,X and abs,Y
// forms, run on py65's 65C02 core. Each function returns 1 when every check in it passes.
unsigned char buf[8];
int r;

int indirect() {
    r = 0;
    asm {
        ldai g_buf
        sta.z ptr
        ldai_hi g_buf
        sta.z ptr+1
        ldai 0x11
        sta (ptr)
        ldyi 1
        ldai 0x22
        sta (ptr), y
        ldxi 0
        lda (ptr+x)
        cmpi 0x11
        bne Lind_fail
        lda (ptr)
        cmpi 0x11
        bne Lind_fail
        lda (ptr), y
        cmpi 0x22
        bne Lind_fail
        ldai 1
        sta g_r
    Lind_fail:
    }
    return r;
}

int indexed() {
    r = 0;
    asm {
        ldxi 2
        ldai 0x44
        sta g_buf, x
        ldyi 2
        lda g_buf, y
        cmpi 0x44
        bne Lidx_fail
        ldxi 3
        ldai 0x55
        sta g_buf, x
        stz g_buf, x
        lda g_buf+3
        bne Lidx_fail
        ldai 0x66
        sta g_buf+4
        stz g_buf+4
        lda g_buf+4
        bne Lidx_fail
        ldai 2
        sta g_r
    Lidx_fail:
    }
    return r;
}

int zero_page_indexed() {
    r = 0;
    asm {
        ldxi 1
        ldai 0x77
        sta.z ptr, x
        lda.z ptr+1
        cmpi 0x77
        bne Lzpx_fail
        ldyi 1
        ldx.z ptr, y
        cpxi 0x77
        bne Lzpx_fail
        ldxi 1
        stz.z ptr, x
        lda.z ptr+1
        bne Lzpx_fail
        ldai 4
        sta g_r
    Lzpx_fail:
    }
    return r;
}

int main() {
    return indirect() + indexed() + zero_page_indexed();
}
