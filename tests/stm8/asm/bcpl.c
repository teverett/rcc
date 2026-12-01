// STM8 BCPL: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x90 0x10 0x12 0x34 0x90 0x12 0x12 0x34 0x90 0x14 0x12 0x34 0x90 0x16 0x12 0x34
// EXPECT_BYTES: 0x90 0x18 0x12 0x34 0x90 0x1A 0x12 0x34 0x90 0x1C 0x12 0x34 0x90 0x1E 0x12 0x34
int main() {
#if defined(__STM8__)
    asm {
            bcpl $1234,#0
            bcpl $1234,#1
            bcpl $1234,#2
            bcpl $1234,#3
            bcpl $1234,#4
            bcpl $1234,#5
            bcpl $1234,#6
            bcpl $1234,#7
    }
#endif
    return 0;
}
