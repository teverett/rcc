// 8008 LrM and LMr: loads from and stores to the byte at H,L (register code M = 111).
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0xC7 0xCF 0xD7 0xDF 0xE7 0xEF 0xF7 0xF8 0xF9 0xFA 0xFB 0xFC 0xFD 0xFE 0xC7 0xCF 0xD7 0xDF 0xE7 0xEF 0xF7 0xF8 0xF9 0xFA
// EXPECT_BYTES: 0xFB 0xFC 0xFD 0xFE
int main() {
#if defined(__8008__)
    asm {
        lam
        lbm
        lcm
        ldm
        lem
        lhm
        llm
        lma
        lmb
        lmc
        lmd
        lme
        lmh
        lml
        mov a, m
        mov b, m
        mov c, m
        mov d, m
        mov e, m
        mov h, m
        mov l, m
        mov m, a
        mov m, b
        mov m, c
        mov m, d
        mov m, e
        mov m, h
        mov m, l
    }
#endif
    return 0;
}
