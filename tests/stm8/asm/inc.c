// STM8 INC: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x4C 0x3C 0x10 0x72 0x5C 0x12 0x34 0x7C 0x6C 0x10 0x72 0x4C 0x12 0x34 0x90 0x7C
// EXPECT_BYTES: 0x90 0x6C 0x10 0x90 0x4C 0x12 0x34 0x0C 0x10 0x92 0x3C 0x10 0x72 0x3C 0x12 0x34
// EXPECT_BYTES: 0x92 0x6C 0x10 0x72 0x6C 0x12 0x34 0x91 0x6C 0x10
int main() {
#if defined(__STM8__)
    asm {
            inc a
            inc $10
            inc $1234
            inc (x)
            inc ($10,x)
            inc ($1234,x)
            inc (y)
            inc ($10,y)
            inc ($1234,y)
            inc ($10,sp)
            inc [$10.w]
            inc [$1234.w]
            inc ([$10.w],x)
            inc ([$1234.w],x)
            inc ([$10.w],y)
    }
#endif
    return 0;
}
