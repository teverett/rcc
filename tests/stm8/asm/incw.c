// STM8 INCW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x5C 0x90 0x5C
int main() {
#if defined(__STM8__)
    asm {
            incw x
            incw y
    }
#endif
    return 0;
}
