// STM8 BSET: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x72 0x10 0x12 0x34 0x72 0x12 0x12 0x34 0x72 0x14 0x12 0x34 0x72 0x16 0x12 0x34
// EXPECT_BYTES: 0x72 0x18 0x12 0x34 0x72 0x1A 0x12 0x34 0x72 0x1C 0x12 0x34 0x72 0x1E 0x12 0x34
int main() {
#if defined(__STM8__)
    asm {
            bset $1234,#0
            bset $1234,#1
            bset $1234,#2
            bset $1234,#3
            bset $1234,#4
            bset $1234,#5
            bset $1234,#6
            bset $1234,#7
    }
#endif
    return 0;
}
