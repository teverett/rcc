// AArch64 exception generation and return.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD69F03E0 0xD6BF03E0 0xD4000001 0xD4000021 0xD4024681 0xD41FFFE1
// EXPECT_WORDS: 0xD4000002 0xD4000022 0xD4024682 0xD41FFFE2 0xD4000003 0xD4000023
// EXPECT_WORDS: 0xD4024683 0xD41FFFE3 0xD4200000 0xD4200020 0xD4224680 0xD43FFFE0
// EXPECT_WORDS: 0xD4400000 0xD4400020 0xD4424680 0xD45FFFE0 0xD4A00001 0xD4A00AA1
// EXPECT_WORDS: 0xD4A00002 0xD4A00AA2 0xD4A00003 0xD4A00AA3 0x00000000 0x0000FFFF
// EXPECT_WORDS: 0x00001234
int main() {
#if defined(__aarch64__)
    asm {
        eret
        drps
        svc 0
        svc 1
        svc 0x1234
        svc 0xffff
        hvc 0
        hvc 1
        hvc 0x1234
        hvc 0xffff
        smc 0
        smc 1
        smc 0x1234
        smc 0xffff
        brk 0
        brk 1
        brk 0x1234
        brk 0xffff
        hlt 0
        hlt 1
        hlt 0x1234
        hlt 0xffff
        dcps1
        dcps1 0x55
        dcps2
        dcps2 0x55
        dcps3
        dcps3 0x55
        udf 0
        udf 0xffff
        udf 0x1234
    }
#endif
    return 0;
}
