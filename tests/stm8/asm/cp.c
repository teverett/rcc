// STM8 CP: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xA1 0x55 0xB1 0x10 0xC1 0x12 0x34 0xF1 0xE1 0x10 0xD1 0x12 0x34 0x90 0xF1 0x90
// EXPECT_BYTES: 0xE1 0x10 0x90 0xD1 0x12 0x34 0x11 0x10 0x92 0xC1 0x10 0x72 0xC1 0x12 0x34 0x92
// EXPECT_BYTES: 0xD1 0x10 0x72 0xD1 0x12 0x34 0x91 0xD1 0x10
int main() {
#if defined(__STM8__)
    asm {
            cp a,#$55
            cp a,$10
            cp a,$1234
            cp a,(x)
            cp a,($10,x)
            cp a,($1234,x)
            cp a,(y)
            cp a,($10,y)
            cp a,($1234,y)
            cp a,($10,sp)
            cp a,[$10.w]
            cp a,[$1234.w]
            cp a,([$10.w],x)
            cp a,([$1234.w],x)
            cp a,([$10.w],y)
    }
#endif
    return 0;
}
