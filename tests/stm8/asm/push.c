// STM8 PUSH: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x88 0x8A 0x4B 0x55 0x3B 0x12 0x34
int main() {
#if defined(__STM8__)
    asm {
            push a
            push cc
            push #$55
            push $1234
    }
#endif
    return 0;
}
