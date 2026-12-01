// STM8 JRA: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x20 0xFE 0x20 0x01 0x9D 0x9D 0x20 0x7F 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D
// EXPECT_BYTES: 0x9D 0x9D 0x9D 0x9D 0x9D 0x9D 0x20 0x80
int main() {
#if defined(__STM8__)
    asm {
    L_0:     jra L_0
            jra L_1
            nop
    L_1:     nop
            jra L_2
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
    L_2:     nop
    L_3:     nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            nop
            jra L_3
    }
#endif
    return 0;
}
