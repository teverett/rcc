// Integer arithmetic: XO-form add/subtract/multiply/divide with their o/./o. forms, and the D-form immediates.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x7C642A14 0x7C642A15 0x7C642E14 0x7C642E15 0x7FE08A14 0x7C642814 0x7C642815 0x7C642C14
// EXPECT_WORDS: 0x7C642C15 0x7FE08814 0x7C642914 0x7C642915 0x7C642D14 0x7C642D15 0x7FE08914 0x7C642BD6
// EXPECT_WORDS: 0x7C642BD7 0x7C642FD6 0x7C642FD7 0x7FE08BD6 0x7C642B96 0x7C642B97 0x7C642F96 0x7C642F97
// EXPECT_WORDS: 0x7FE08B96 0x7C6429D6 0x7C6429D7 0x7C642DD6 0x7C642DD7 0x7FE089D6 0x7C642850 0x7C642851
// EXPECT_WORDS: 0x7C642C50 0x7C642C51 0x7FE08850 0x7C642810 0x7C642811 0x7C642C10 0x7C642C11 0x7FE08810
// EXPECT_WORDS: 0x7C642910 0x7C642911 0x7C642D10 0x7C642D11 0x7FE08910 0x7C642896 0x7C642897 0x7FE08896
// EXPECT_WORDS: 0x7C642816 0x7C642817 0x7FE08816 0x7C6401D4 0x7C6401D5 0x7C6405D4 0x7C6405D5 0x7FE001D4
// EXPECT_WORDS: 0x7C640194 0x7C640195 0x7C640594 0x7C640595 0x7FE00194 0x7C6400D0 0x7C6400D1 0x7C6404D0
// EXPECT_WORDS: 0x7C6404D1 0x7FE000D0 0x7C6401D0 0x7C6401D1 0x7C6405D0 0x7C6405D1 0x7FE001D0 0x7C640190
// EXPECT_WORDS: 0x7C640191 0x7C640590 0x7C640591 0x7FE00190 0x38640000 0x3BE10001 0x381FFFFF 0x38647FFF
// EXPECT_WORDS: 0x3BE18000 0x3C640000 0x3FE10001 0x3C1FFFFF 0x3C647FFF 0x3FE18000 0x3C1FFFFF 0x30640005
// EXPECT_WORDS: 0x33E1FFFB 0x301F7FFF 0x34640005 0x37E1FFFB 0x341F8000 0x1C640003 0x1FE1FFFD 0x1C1F7FFF
// EXPECT_WORDS: 0x20640007 0x23E1FFF9 0x201F8000
int main() {
#if defined(__POWERPC__)
    asm {
        add r3,r4,r5
        add. r3,r4,r5
        addo r3,r4,r5
        addo. r3,r4,r5
        add r31,r0,r17
        addc r3,r4,r5
        addc. r3,r4,r5
        addco r3,r4,r5
        addco. r3,r4,r5
        addc r31,r0,r17
        adde r3,r4,r5
        adde. r3,r4,r5
        addeo r3,r4,r5
        addeo. r3,r4,r5
        adde r31,r0,r17
        divw r3,r4,r5
        divw. r3,r4,r5
        divwo r3,r4,r5
        divwo. r3,r4,r5
        divw r31,r0,r17
        divwu r3,r4,r5
        divwu. r3,r4,r5
        divwuo r3,r4,r5
        divwuo. r3,r4,r5
        divwu r31,r0,r17
        mullw r3,r4,r5
        mullw. r3,r4,r5
        mullwo r3,r4,r5
        mullwo. r3,r4,r5
        mullw r31,r0,r17
        subf r3,r4,r5
        subf. r3,r4,r5
        subfo r3,r4,r5
        subfo. r3,r4,r5
        subf r31,r0,r17
        subfc r3,r4,r5
        subfc. r3,r4,r5
        subfco r3,r4,r5
        subfco. r3,r4,r5
        subfc r31,r0,r17
        subfe r3,r4,r5
        subfe. r3,r4,r5
        subfeo r3,r4,r5
        subfeo. r3,r4,r5
        subfe r31,r0,r17
        mulhw r3,r4,r5
        mulhw. r3,r4,r5
        mulhw r31,r0,r17
        mulhwu r3,r4,r5
        mulhwu. r3,r4,r5
        mulhwu r31,r0,r17
        addme r3,r4
        addme. r3,r4
        addmeo r3,r4
        addmeo. r3,r4
        addme r31,r0
        addze r3,r4
        addze. r3,r4
        addzeo r3,r4
        addzeo. r3,r4
        addze r31,r0
        neg r3,r4
        neg. r3,r4
        nego r3,r4
        nego. r3,r4
        neg r31,r0
        subfme r3,r4
        subfme. r3,r4
        subfmeo r3,r4
        subfmeo. r3,r4
        subfme r31,r0
        subfze r3,r4
        subfze. r3,r4
        subfzeo r3,r4
        subfzeo. r3,r4
        subfze r31,r0
        addi r3,r4,0
        addi r31,r1,1
        addi r0,r31,-1
        addi r3,r4,32767
        addi r31,r1,-32768
        addis r3,r4,0
        addis r31,r1,1
        addis r0,r31,-1
        addis r3,r4,32767
        addis r31,r1,-32768
        addis r0,r31,65535
        addic r3,r4,5
        addic r31,r1,-5
        addic r0,r31,32767
        addic. r3,r4,5
        addic. r31,r1,-5
        addic. r0,r31,-32768
        mulli r3,r4,3
        mulli r31,r1,-3
        mulli r0,r31,32767
        subfic r3,r4,7
        subfic r31,r1,-7
        subfic r0,r31,-32768
    }
#endif
    return 0;
}
