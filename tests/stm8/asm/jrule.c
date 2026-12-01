// STM8 JRULE: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x23 0xFE 0x23 0x01 0x9D 0x9D
int main() {
#if defined(__STM8__)
    asm {
    L_0:     jrule L_0
            jrule L_1
            nop
    L_1:     nop
    }
#endif
    return 0;
}
