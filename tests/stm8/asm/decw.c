// STM8 DECW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x5A 0x90 0x5A
int main() {
#if defined(__STM8__)
    asm {
            decw x
            decw y
    }
#endif
    return 0;
}
