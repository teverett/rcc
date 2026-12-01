// STM8 NEG: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x40 0x30 0x10 0x72 0x50 0x12 0x34 0x70 0x60 0x10 0x72 0x40 0x12 0x34 0x90 0x70
// EXPECT_BYTES: 0x90 0x60 0x10 0x90 0x40 0x12 0x34 0x00 0x10 0x92 0x30 0x10 0x72 0x30 0x12 0x34
// EXPECT_BYTES: 0x92 0x60 0x10 0x72 0x60 0x12 0x34 0x91 0x60 0x10
int main() {
#if defined(__STM8__)
    asm {
            neg a
            neg $10
            neg $1234
            neg (x)
            neg ($10,x)
            neg ($1234,x)
            neg (y)
            neg ($10,y)
            neg ($1234,y)
            neg ($10,sp)
            neg [$10.w]
            neg [$1234.w]
            neg ([$10.w],x)
            neg ([$1234.w],x)
            neg ([$10.w],y)
    }
#endif
    return 0;
}
