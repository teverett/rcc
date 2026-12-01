// ARM mrs/msr status register access.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE10F1000 0xE10F1000 0xE14F1000 0xE128F002 0xE124F002 0xE12CF002
// EXPECT_WORDS: 0xE121F002 0xE122F002 0xE124F002 0xE128F002 0xE129F002 0xE12FF002
// EXPECT_WORDS: 0xE161F002 0xE16FF002 0xE16CF002 0xE328F20F 0xE324F80F 0xE321F013
// EXPECT_WORDS: 0xE329F0D3 0xE36FF0FF
int main() {
#if defined(__ARMV7A__)
    asm {
        mrs r1, apsr
        mrs r1, cpsr
        mrs r1, spsr
        msr apsr_nzcvq, r2
        msr apsr_g, r2
        msr apsr_nzcvqg, r2
        msr cpsr_c, r2
        msr cpsr_x, r2
        msr cpsr_s, r2
        msr cpsr_f, r2
        msr cpsr_fc, r2
        msr cpsr_fsxc, r2
        msr spsr_c, r2
        msr spsr_fsxc, r2
        msr spsr_sf, r2
        msr apsr_nzcvq, 0xf0000000
        msr apsr_g, 0xf0000
        msr cpsr_c, 0x13
        msr cpsr_fc, 0xd3
        msr spsr_fsxc, 0xff
    }
#endif
    return 0;
}
