// STM8 PUSHW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x89 0x90 0x89
int main() {
#if defined(__STM8__)
    asm {
            pushw x
            pushw y
    }
#endif
    return 0;
}
