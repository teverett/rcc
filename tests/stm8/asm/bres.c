// STM8 BRES: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x72 0x11 0x12 0x34 0x72 0x13 0x12 0x34 0x72 0x15 0x12 0x34 0x72 0x17 0x12 0x34
// EXPECT_BYTES: 0x72 0x19 0x12 0x34 0x72 0x1B 0x12 0x34 0x72 0x1D 0x12 0x34 0x72 0x1F 0x12 0x34
int main() {
#if defined(__STM8__)
    asm {
            bres $1234,#0
            bres $1234,#1
            bres $1234,#2
            bres $1234,#3
            bres $1234,#4
            bres $1234,#5
            bres $1234,#6
            bres $1234,#7
    }
#endif
    return 0;
}
