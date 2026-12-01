// STM8 OR: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xAA 0x55 0xBA 0x10 0xCA 0x12 0x34 0xFA 0xEA 0x10 0xDA 0x12 0x34 0x90 0xFA 0x90
// EXPECT_BYTES: 0xEA 0x10 0x90 0xDA 0x12 0x34 0x1A 0x10 0x92 0xCA 0x10 0x72 0xCA 0x12 0x34 0x92
// EXPECT_BYTES: 0xDA 0x10 0x72 0xDA 0x12 0x34 0x91 0xDA 0x10
int main() {
#if defined(__STM8__)
    asm {
            or a,#$55
            or a,$10
            or a,$1234
            or a,(x)
            or a,($10,x)
            or a,($1234,x)
            or a,(y)
            or a,($10,y)
            or a,($1234,y)
            or a,($10,sp)
            or a,[$10.w]
            or a,[$1234.w]
            or a,([$10.w],x)
            or a,([$1234.w],x)
            or a,([$10.w],y)
    }
#endif
    return 0;
}
