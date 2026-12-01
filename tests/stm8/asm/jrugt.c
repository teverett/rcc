// STM8 JRUGT: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x22 0xFE 0x22 0x01 0x9D 0x9D
int main() {
#if defined(__STM8__)
    asm {
    L_0:     jrugt L_0
            jrugt L_1
            nop
    L_1:     nop
    }
#endif
    return 0;
}
