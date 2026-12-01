// STM8 BCCM: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x90 0x11 0x12 0x34 0x90 0x13 0x12 0x34 0x90 0x15 0x12 0x34 0x90 0x17 0x12 0x34
// EXPECT_BYTES: 0x90 0x19 0x12 0x34 0x90 0x1B 0x12 0x34 0x90 0x1D 0x12 0x34 0x90 0x1F 0x12 0x34
int main() {
#if defined(__STM8__)
    asm {
            bccm $1234,#0
            bccm $1234,#1
            bccm $1234,#2
            bccm $1234,#3
            bccm $1234,#4
            bccm $1234,#5
            bccm $1234,#6
            bccm $1234,#7
    }
#endif
    return 0;
}
