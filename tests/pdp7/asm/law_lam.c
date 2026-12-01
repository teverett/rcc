// PDP-7 law (loads the instruction word itself) and the assembler's lam (law 17777, or `lam -N`
// for -N), run on open-simh's pdp7. The handbook: "LAM -60 (same as LAW 17720)".
// EXPECT_WORDS: 761234 040270 777777 040271 777720 040272 760000 040273 777777 040274
// EXPECT_REG: 270 761234
// EXPECT_REG: 271 777777
// EXPECT_REG: 272 777720
// EXPECT_REG: 273 760000
// EXPECT_REG: 274 777777
// EXPECT_REG: AC 777776
int r;
int main() {
#if defined(__PDP7__)
    asm {
        law 01234
        dac 0270
        lam
        dac 0271
        lam -060
        dac 0272
        lam -8192
        dac 0273
        law 017777
        dac 0274
        lam -1
        tad 0274
        dac G_r
    }
#endif
    return r;
}
