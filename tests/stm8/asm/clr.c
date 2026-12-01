// STM8 CLR: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x4F 0x3F 0x10 0x72 0x5F 0x12 0x34 0x7F 0x6F 0x10 0x72 0x4F 0x12 0x34 0x90 0x7F
// EXPECT_BYTES: 0x90 0x6F 0x10 0x90 0x4F 0x12 0x34 0x0F 0x10 0x92 0x3F 0x10 0x72 0x3F 0x12 0x34
// EXPECT_BYTES: 0x92 0x6F 0x10 0x72 0x6F 0x12 0x34 0x91 0x6F 0x10
int main() {
#if defined(__STM8__)
    asm {
            clr a
            clr $10
            clr $1234
            clr (x)
            clr ($10,x)
            clr ($1234,x)
            clr (y)
            clr ($10,y)
            clr ($1234,y)
            clr ($10,sp)
            clr [$10.w]
            clr [$1234.w]
            clr ([$10.w],x)
            clr ([$1234.w],x)
            clr ([$10.w],y)
    }
#endif
    return 0;
}
