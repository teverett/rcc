// STM8 DEC: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x4A 0x3A 0x10 0x72 0x5A 0x12 0x34 0x7A 0x6A 0x10 0x72 0x4A 0x12 0x34 0x90 0x7A
// EXPECT_BYTES: 0x90 0x6A 0x10 0x90 0x4A 0x12 0x34 0x0A 0x10 0x92 0x3A 0x10 0x72 0x3A 0x12 0x34
// EXPECT_BYTES: 0x92 0x6A 0x10 0x72 0x6A 0x12 0x34 0x91 0x6A 0x10
int main() {
#if defined(__STM8__)
    asm {
            dec a
            dec $10
            dec $1234
            dec (x)
            dec ($10,x)
            dec ($1234,x)
            dec (y)
            dec ($10,y)
            dec ($1234,y)
            dec ($10,sp)
            dec [$10.w]
            dec [$1234.w]
            dec ([$10.w],x)
            dec ([$1234.w],x)
            dec ([$10.w],y)
    }
#endif
    return 0;
}
