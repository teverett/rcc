// STM8 TNZ: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x4D 0x3D 0x10 0x72 0x5D 0x12 0x34 0x7D 0x6D 0x10 0x72 0x4D 0x12 0x34 0x90 0x7D
// EXPECT_BYTES: 0x90 0x6D 0x10 0x90 0x4D 0x12 0x34 0x0D 0x10 0x92 0x3D 0x10 0x72 0x3D 0x12 0x34
// EXPECT_BYTES: 0x92 0x6D 0x10 0x72 0x6D 0x12 0x34 0x91 0x6D 0x10
int main() {
#if defined(__STM8__)
    asm {
            tnz a
            tnz $10
            tnz $1234
            tnz (x)
            tnz ($10,x)
            tnz ($1234,x)
            tnz (y)
            tnz ($10,y)
            tnz ($1234,y)
            tnz ($10,sp)
            tnz [$10.w]
            tnz [$1234.w]
            tnz ([$10.w],x)
            tnz ([$1234.w],x)
            tnz ([$10.w],y)
    }
#endif
    return 0;
}
