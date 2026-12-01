// MIPS II register trap-on-condition instructions.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x01090030 0x010900F0 0x03F0FFF0 0x01090031 0x010900F1 0x03F0FFF1
// EXPECT_WORDS: 0x01090032 0x010900F2 0x03F0FFF2 0x01090033 0x010900F3 0x03F0FFF3
// EXPECT_WORDS: 0x01090034 0x010900F4 0x03F0FFF4 0x01090036 0x010900F6 0x03F0FFF6
int main() {
#if defined(__R10000__)
    asm {
        tge t0,t1
        tge t0,t1,3
        tge ra,s0,1023
        tgeu t0,t1
        tgeu t0,t1,3
        tgeu ra,s0,1023
        tlt t0,t1
        tlt t0,t1,3
        tlt ra,s0,1023
        tltu t0,t1
        tltu t0,t1,3
        tltu ra,s0,1023
        teq t0,t1
        teq t0,t1,3
        teq ra,s0,1023
        tne t0,t1
        tne t0,t1,3
        tne ra,s0,1023
    }
#endif
    return 0;
}
