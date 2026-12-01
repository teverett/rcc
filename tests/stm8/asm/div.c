// STM8 DIV: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x62 0x90 0x62 0x65
int main() {
#if defined(__STM8__)
    asm {
            div x,a
            div y,a
            div x,y
    }
#endif
    return 0;
}
