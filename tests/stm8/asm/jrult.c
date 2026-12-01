// STM8 JRULT: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x25 0xFE 0x25 0x01 0x9D 0x9D
int main() {
#if defined(__STM8__)
    asm {
    L_0:     jrult L_0
            jrult L_1
            nop
    L_1:     nop
    }
#endif
    return 0;
}
