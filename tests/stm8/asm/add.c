// STM8 ADD: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xAB 0x55 0xBB 0x10 0xCB 0x12 0x34 0xFB 0xEB 0x10 0xDB 0x12 0x34 0x90 0xFB 0x90
// EXPECT_BYTES: 0xEB 0x10 0x90 0xDB 0x12 0x34 0x1B 0x10 0x92 0xCB 0x10 0x72 0xCB 0x12 0x34 0x92
// EXPECT_BYTES: 0xDB 0x10 0x72 0xDB 0x12 0x34 0x91 0xDB 0x10
int main() {
#if defined(__STM8__)
    asm {
            add a,#$55
            add a,$10
            add a,$1234
            add a,(x)
            add a,($10,x)
            add a,($1234,x)
            add a,(y)
            add a,($10,y)
            add a,($1234,y)
            add a,($10,sp)
            add a,[$10.w]
            add a,[$1234.w]
            add a,([$10.w],x)
            add a,([$1234.w],x)
            add a,([$10.w],y)
    }
#endif
    return 0;
}
