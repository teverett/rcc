// STM8 CLRW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x5F 0x90 0x5F
int main() {
#if defined(__STM8__)
    asm {
            clrw x
            clrw y
    }
#endif
    return 0;
}
