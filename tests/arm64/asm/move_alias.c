// AArch64 mov (register, sp, wide and bitmask immediate).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD2800000 0xD2800020 0xD29FFFE0 0xD2A00020 0xD2BFFFE0 0xD2C24680
// EXPECT_WORDS: 0xD2F579A0 0x92800000 0x92800020 0x929FFFE0 0x929DB960 0x92A00020
// EXPECT_WORDS: 0x92DFFFE0 0x52800000 0x529FFFE0 0x52A00020 0x52BFFFE0 0x12800000
// EXPECT_WORDS: 0x12800000 0x12800020 0x12BDB960 0xB200F3E0 0xB2089FE0 0xB27FF7E0
// EXPECT_WORDS: 0x3200F3E0 0x3204CFE0 0xB2781FFF 0x321E0FFF 0xAA0203E1 0x2A0203E1
// EXPECT_WORDS: 0xAA1F03E1 0x2A1F03E1 0xAA0003FE 0x9100003F 0x910003E1 0x1100003F
// EXPECT_WORDS: 0x110003E1 0x910003FF
int main() {
#if defined(__aarch64__)
    asm {
        mov x0, 0
        mov x0, 1
        mov x0, 0xffff
        mov x0, 0x10000
        mov x0, 0xffff0000
        mov x0, 0x123400000000
        mov x0, 0xabcd000000000000
        mov x0, -1
        mov x0, -2
        mov x0, -0x10000
        mov x0, 0xffffffffffff1234
        mov x0, 0xfffffffffffeffff
        mov x0, 0xffff0000ffffffff
        mov w0, 0
        mov w0, 0xffff
        mov w0, 0x10000
        mov w0, 0xffff0000
        mov w0, 0xffffffff
        mov w0, -1
        mov w0, 0xfffffffe
        mov w0, 0x1234ffff
        mov x0, 0x5555555555555555
        mov x0, 0xff00ff00ff00ff00
        mov x0, 0x7ffffffffffffffe
        mov w0, 0x55555555
        mov w0, 0xf0f0f0f0
        mov sp, 0xff00
        mov wsp, 0x3c
        mov x1, x2
        mov w1, w2
        mov x1, xzr
        mov w1, wzr
        mov x30, x0
        mov sp, x1
        mov x1, sp
        mov wsp, w1
        mov w1, wsp
        mov sp, sp
    }
#endif
    return 0;
}
