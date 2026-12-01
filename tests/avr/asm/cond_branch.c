// AVR conditional branches (brbs/brbc aliases), backward and forward.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0xF3F9 0xF009 0x0000 0xF7F9 0xF409 0x0000 0xF3F8 0xF008 0x0000 0xF7F8 0xF408 0x0000
// EXPECT_WORDS: 0xF7F8 0xF408 0x0000 0xF3F8 0xF008 0x0000 0xF3FA 0xF00A 0x0000 0xF7FA 0xF40A 0x0000
// EXPECT_WORDS: 0xF7FC 0xF40C 0x0000 0xF3FC 0xF00C 0x0000 0xF3FD 0xF00D 0x0000 0xF7FD 0xF40D 0x0000
// EXPECT_WORDS: 0xF3FE 0xF00E 0x0000 0xF7FE 0xF40E 0x0000 0xF3FB 0xF00B 0x0000 0xF7FB 0xF40B 0x0000
// EXPECT_WORDS: 0xF3FF 0xF00F 0x0000 0xF7FF 0xF40F 0x0000
int main() {
#if defined(__AVR__)
    asm {
        cond_branch_0a: breq cond_branch_0a
        breq cond_branch_0b
        nop
        cond_branch_0b:
        cond_branch_1a: brne cond_branch_1a
        brne cond_branch_1b
        nop
        cond_branch_1b:
        cond_branch_2a: brcs cond_branch_2a
        brcs cond_branch_2b
        nop
        cond_branch_2b:
        cond_branch_3a: brcc cond_branch_3a
        brcc cond_branch_3b
        nop
        cond_branch_3b:
        cond_branch_4a: brsh cond_branch_4a
        brsh cond_branch_4b
        nop
        cond_branch_4b:
        cond_branch_5a: brlo cond_branch_5a
        brlo cond_branch_5b
        nop
        cond_branch_5b:
        cond_branch_6a: brmi cond_branch_6a
        brmi cond_branch_6b
        nop
        cond_branch_6b:
        cond_branch_7a: brpl cond_branch_7a
        brpl cond_branch_7b
        nop
        cond_branch_7b:
        cond_branch_8a: brge cond_branch_8a
        brge cond_branch_8b
        nop
        cond_branch_8b:
        cond_branch_9a: brlt cond_branch_9a
        brlt cond_branch_9b
        nop
        cond_branch_9b:
        cond_branch_10a: brhs cond_branch_10a
        brhs cond_branch_10b
        nop
        cond_branch_10b:
        cond_branch_11a: brhc cond_branch_11a
        brhc cond_branch_11b
        nop
        cond_branch_11b:
        cond_branch_12a: brts cond_branch_12a
        brts cond_branch_12b
        nop
        cond_branch_12b:
        cond_branch_13a: brtc cond_branch_13a
        brtc cond_branch_13b
        nop
        cond_branch_13b:
        cond_branch_14a: brvs cond_branch_14a
        brvs cond_branch_14b
        nop
        cond_branch_14b:
        cond_branch_15a: brvc cond_branch_15a
        brvc cond_branch_15b
        nop
        cond_branch_15b:
        cond_branch_16a: brie cond_branch_16a
        brie cond_branch_16b
        nop
        cond_branch_16b:
        cond_branch_17a: brid cond_branch_17a
        brid cond_branch_17b
        nop
        cond_branch_17b:
    }
#endif
    return 0;
}
