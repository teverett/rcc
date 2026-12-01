// STM8 POP: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x84 0x86 0x32 0x12 0x34
int main() {
#if defined(__STM8__)
    asm {
            pop a
            pop cc
            pop $1234
    }
#endif
    return 0;
}
