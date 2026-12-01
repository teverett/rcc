// STM8 SRLW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x54 0x90 0x54
int main() {
#if defined(__STM8__)
    asm {
            srlw x
            srlw y
    }
#endif
    return 0;
}
