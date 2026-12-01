// STM8 ADC: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xA9 0x55 0xB9 0x10 0xC9 0x12 0x34 0xF9 0xE9 0x10 0xD9 0x12 0x34 0x90 0xF9 0x90
// EXPECT_BYTES: 0xE9 0x10 0x90 0xD9 0x12 0x34 0x19 0x10 0x92 0xC9 0x10 0x72 0xC9 0x12 0x34 0x92
// EXPECT_BYTES: 0xD9 0x10 0x72 0xD9 0x12 0x34 0x91 0xD9 0x10
int main() {
#if defined(__STM8__)
    asm {
            adc a,#$55
            adc a,$10
            adc a,$1234
            adc a,(x)
            adc a,($10,x)
            adc a,($1234,x)
            adc a,(y)
            adc a,($10,y)
            adc a,($1234,y)
            adc a,($10,sp)
            adc a,[$10.w]
            adc a,[$1234.w]
            adc a,([$10.w],x)
            adc a,([$1234.w],x)
            adc a,([$10.w],y)
    }
#endif
    return 0;
}
