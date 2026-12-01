// STM8 SRA: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x47 0x37 0x10 0x72 0x57 0x12 0x34 0x77 0x67 0x10 0x72 0x47 0x12 0x34 0x90 0x77
// EXPECT_BYTES: 0x90 0x67 0x10 0x90 0x47 0x12 0x34 0x07 0x10 0x92 0x37 0x10 0x72 0x37 0x12 0x34
// EXPECT_BYTES: 0x92 0x67 0x10 0x72 0x67 0x12 0x34 0x91 0x67 0x10
int main() {
#if defined(__STM8__)
    asm {
            sra a
            sra $10
            sra $1234
            sra (x)
            sra ($10,x)
            sra ($1234,x)
            sra (y)
            sra ($10,y)
            sra ($1234,y)
            sra ($10,sp)
            sra [$10.w]
            sra [$1234.w]
            sra ([$10.w],x)
            sra ([$1234.w],x)
            sra ([$10.w],y)
    }
#endif
    return 0;
}
