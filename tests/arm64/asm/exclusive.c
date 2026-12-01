// AArch64 load/store exclusive.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xC8007C41 0x88007C41 0xC8057FE1 0xC81E7FBF 0xC800FC41 0x8800FC41
// EXPECT_WORDS: 0xC805FFE1 0xC81EFFBF 0x08007C41 0x08057FFF 0x0800FC41 0x0805FFFF
// EXPECT_WORDS: 0x48007C41 0x48057FFF 0x4800FC41 0x4805FFFF 0xC85F7C41 0x885F7C41
// EXPECT_WORDS: 0xC85F7FFE 0xC85F7C1F 0xC85F7C41 0xC85FFC41 0x885FFC41 0xC85FFFFE
// EXPECT_WORDS: 0xC85FFC1F 0xC85FFC41 0x085F7C41 0x085F7FFE 0x085FFC41 0x085FFFFE
// EXPECT_WORDS: 0x485F7C41 0x485F7FFE 0x485FFC41 0x485FFFFE 0xC8200861 0x88200861
// EXPECT_WORDS: 0xC8290BE1 0xC8208861 0x88208861 0xC8298BE1 0xC87F0861 0x887F0861
// EXPECT_WORDS: 0xC87F7BFD 0xC87F8861 0x887F8861 0xC87FFBFD
int main() {
#if defined(__aarch64__)
    asm {
        stxr w0, x1, [x2]
        stxr w0, w1, [x2]
        stxr w5, x1, [sp]
        stxr w30, xzr, [x29]
        stlxr w0, x1, [x2]
        stlxr w0, w1, [x2]
        stlxr w5, x1, [sp]
        stlxr w30, xzr, [x29]
        stxrb w0, w1, [x2]
        stxrb w5, wzr, [sp]
        stlxrb w0, w1, [x2]
        stlxrb w5, wzr, [sp]
        stxrh w0, w1, [x2]
        stxrh w5, wzr, [sp]
        stlxrh w0, w1, [x2]
        stlxrh w5, wzr, [sp]
        ldxr x1, [x2]
        ldxr w1, [x2]
        ldxr x30, [sp]
        ldxr xzr, [x0]
        ldxr x1, [x2+0]
        ldaxr x1, [x2]
        ldaxr w1, [x2]
        ldaxr x30, [sp]
        ldaxr xzr, [x0]
        ldaxr x1, [x2+0]
        ldxrb w1, [x2]
        ldxrb w30, [sp]
        ldaxrb w1, [x2]
        ldaxrb w30, [sp]
        ldxrh w1, [x2]
        ldxrh w30, [sp]
        ldaxrh w1, [x2]
        ldaxrh w30, [sp]
        stxp w0, x1, x2, [x3]
        stxp w0, w1, w2, [x3]
        stxp w9, x1, x2, [sp]
        stlxp w0, x1, x2, [x3]
        stlxp w0, w1, w2, [x3]
        stlxp w9, x1, x2, [sp]
        ldxp x1, x2, [x3]
        ldxp w1, w2, [x3]
        ldxp x29, x30, [sp]
        ldaxp x1, x2, [x3]
        ldaxp w1, w2, [x3]
        ldaxp x29, x30, [sp]
    }
#endif
    return 0;
}
