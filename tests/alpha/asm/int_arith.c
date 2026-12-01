// Alpha opcode 0x10 integer arithmetic and compares.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x40220003 0x403FF003 0x40220043 0x403FF043 0x40220123 0x403FF123
// EXPECT_WORDS: 0x40220163 0x403FF163 0x402201E3 0x403FF1E3 0x40220243 0x403FF243
// EXPECT_WORDS: 0x40220363 0x403FF363 0x402203A3 0x403FF3A3 0x40220403 0x403FF403
// EXPECT_WORDS: 0x40220443 0x403FF443 0x40220523 0x403FF523 0x40220563 0x403FF563
// EXPECT_WORDS: 0x402205A3 0x403FF5A3 0x40220643 0x403FF643 0x40220763 0x403FF763
// EXPECT_WORDS: 0x402207A3 0x403FF7A3 0x40220803 0x403FF803 0x40220923 0x403FF923
// EXPECT_WORDS: 0x402209A3 0x403FF9A3 0x40220C03 0x403FFC03 0x40220D23 0x403FFD23
// EXPECT_WORDS: 0x40220DA3 0x403FFDA3
int main() {
#if defined(__alpha__)
    asm {
        addl t0,t1,t2
        addl t0,255,t2
        s4addl t0,t1,t2
        s4addl t0,255,t2
        subl t0,t1,t2
        subl t0,255,t2
        s4subl t0,t1,t2
        s4subl t0,255,t2
        cmpbge t0,t1,t2
        cmpbge t0,255,t2
        s8addl t0,t1,t2
        s8addl t0,255,t2
        s8subl t0,t1,t2
        s8subl t0,255,t2
        cmpult t0,t1,t2
        cmpult t0,255,t2
        addq t0,t1,t2
        addq t0,255,t2
        s4addq t0,t1,t2
        s4addq t0,255,t2
        subq t0,t1,t2
        subq t0,255,t2
        s4subq t0,t1,t2
        s4subq t0,255,t2
        cmpeq t0,t1,t2
        cmpeq t0,255,t2
        s8addq t0,t1,t2
        s8addq t0,255,t2
        s8subq t0,t1,t2
        s8subq t0,255,t2
        cmpule t0,t1,t2
        cmpule t0,255,t2
        addl/v t0,t1,t2
        addl/v t0,255,t2
        subl/v t0,t1,t2
        subl/v t0,255,t2
        cmplt t0,t1,t2
        cmplt t0,255,t2
        addq/v t0,t1,t2
        addq/v t0,255,t2
        subq/v t0,t1,t2
        subq/v t0,255,t2
        cmple t0,t1,t2
        cmple t0,255,t2
    }
#endif
    return 0;
}
