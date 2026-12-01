// STM8 JRNM: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x90 0x2C 0xFD 0x90 0x2C 0x01 0x9D 0x9D
int main() {
#if defined(__STM8__)
    asm {
    L_0:     jrnm L_0
            jrnm L_1
            nop
    L_1:     nop
    }
#endif
    return 0;
}
