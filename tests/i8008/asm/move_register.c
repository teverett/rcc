// 8008 Lr1r2 register-to-register moves, MCS-8 and 8080 spellings (11 DDD SSS).
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0xC0 0xC1 0xC2 0xC3 0xC4 0xC5 0xC6 0xC8 0xC9 0xCA 0xCB 0xCC 0xCD 0xCE 0xD0 0xD1 0xD2 0xD3 0xD4 0xD5 0xD6 0xD8 0xD9 0xDA
// EXPECT_BYTES: 0xDB 0xDC 0xDD 0xDE 0xE0 0xE1 0xE2 0xE3 0xE4 0xE5 0xE6 0xE8 0xE9 0xEA 0xEB 0xEC 0xED 0xEE 0xF0 0xF1 0xF2 0xF3 0xF4 0xF5
// EXPECT_BYTES: 0xF6 0xC0 0xC3 0xC6 0xC8 0xCB 0xCE 0xF0 0xF3 0xF6
int main() {
#if defined(__8008__)
    asm {
        laa
        lab
        lac
        lad
        lae
        lah
        lal
        lba
        lbb
        lbc
        lbd
        lbe
        lbh
        lbl
        lca
        lcb
        lcc
        lcd
        lce
        lch
        lcl
        lda
        ldb
        ldc
        ldd
        lde
        ldh
        ldl
        lea
        leb
        lec
        led
        lee
        leh
        lel
        lha
        lhb
        lhc
        lhd
        lhe
        lhh
        lhl
        lla
        llb
        llc
        lld
        lle
        llh
        lll
        mov a, a
        mov a, d
        mov a, l
        mov b, a
        mov b, d
        mov b, l
        mov l, a
        mov l, d
        mov l, l
    }
#endif
    return 0;
}
