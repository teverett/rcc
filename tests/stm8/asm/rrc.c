// STM8 RRC: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x46 0x36 0x10 0x72 0x56 0x12 0x34 0x76 0x66 0x10 0x72 0x46 0x12 0x34 0x90 0x76
// EXPECT_BYTES: 0x90 0x66 0x10 0x90 0x46 0x12 0x34 0x06 0x10 0x92 0x36 0x10 0x72 0x36 0x12 0x34
// EXPECT_BYTES: 0x92 0x66 0x10 0x72 0x66 0x12 0x34 0x91 0x66 0x10
int main() {
#if defined(__STM8__)
    asm {
            rrc a
            rrc $10
            rrc $1234
            rrc (x)
            rrc ($10,x)
            rrc ($1234,x)
            rrc (y)
            rrc ($10,y)
            rrc ($1234,y)
            rrc ($10,sp)
            rrc [$10.w]
            rrc [$1234.w]
            rrc ([$10.w],x)
            rrc ([$1234.w],x)
            rrc ([$10.w],y)
    }
#endif
    return 0;
}
