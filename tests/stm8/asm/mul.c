// STM8 MUL: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x42 0x90 0x42
int main() {
#if defined(__STM8__)
    asm {
            mul x,a
            mul y,a
    }
#endif
    return 0;
}
