// STM8 SBC: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xA2 0x55 0xB2 0x10 0xC2 0x12 0x34 0xF2 0xE2 0x10 0xD2 0x12 0x34 0x90 0xF2 0x90
// EXPECT_BYTES: 0xE2 0x10 0x90 0xD2 0x12 0x34 0x12 0x10 0x92 0xC2 0x10 0x72 0xC2 0x12 0x34 0x92
// EXPECT_BYTES: 0xD2 0x10 0x72 0xD2 0x12 0x34 0x91 0xD2 0x10
int main() {
#if defined(__STM8__)
    asm {
            sbc a,#$55
            sbc a,$10
            sbc a,$1234
            sbc a,(x)
            sbc a,($10,x)
            sbc a,($1234,x)
            sbc a,(y)
            sbc a,($10,y)
            sbc a,($1234,y)
            sbc a,($10,sp)
            sbc a,[$10.w]
            sbc a,[$1234.w]
            sbc a,([$10.w],x)
            sbc a,([$1234.w],x)
            sbc a,([$10.w],y)
    }
#endif
    return 0;
}
