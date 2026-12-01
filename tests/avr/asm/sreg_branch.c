// AVR brbs/brbc on every SREG bit, backward and forward.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0xF3F8 0xF008 0x0000 0xF7F8 0xF408 0x0000 0xF3F9 0xF009 0x0000 0xF7F9 0xF409 0x0000
// EXPECT_WORDS: 0xF3FA 0xF00A 0x0000 0xF7FA 0xF40A 0x0000 0xF3FB 0xF00B 0x0000 0xF7FB 0xF40B 0x0000
// EXPECT_WORDS: 0xF3FC 0xF00C 0x0000 0xF7FC 0xF40C 0x0000 0xF3FD 0xF00D 0x0000 0xF7FD 0xF40D 0x0000
// EXPECT_WORDS: 0xF3FE 0xF00E 0x0000 0xF7FE 0xF40E 0x0000 0xF3FF 0xF00F 0x0000 0xF7FF 0xF40F 0x0000
int main() {
#if defined(__AVR__)
    asm {
        brbs_0a: brbs 0, brbs_0a
        brbs 0, brbs_0b
        nop
        brbs_0b:
        brbc_0a: brbc 0, brbc_0a
        brbc 0, brbc_0b
        nop
        brbc_0b:
        brbs_1a: brbs 1, brbs_1a
        brbs 1, brbs_1b
        nop
        brbs_1b:
        brbc_1a: brbc 1, brbc_1a
        brbc 1, brbc_1b
        nop
        brbc_1b:
        brbs_2a: brbs 2, brbs_2a
        brbs 2, brbs_2b
        nop
        brbs_2b:
        brbc_2a: brbc 2, brbc_2a
        brbc 2, brbc_2b
        nop
        brbc_2b:
        brbs_3a: brbs 3, brbs_3a
        brbs 3, brbs_3b
        nop
        brbs_3b:
        brbc_3a: brbc 3, brbc_3a
        brbc 3, brbc_3b
        nop
        brbc_3b:
        brbs_4a: brbs 4, brbs_4a
        brbs 4, brbs_4b
        nop
        brbs_4b:
        brbc_4a: brbc 4, brbc_4a
        brbc 4, brbc_4b
        nop
        brbc_4b:
        brbs_5a: brbs 5, brbs_5a
        brbs 5, brbs_5b
        nop
        brbs_5b:
        brbc_5a: brbc 5, brbc_5a
        brbc 5, brbc_5b
        nop
        brbc_5b:
        brbs_6a: brbs 6, brbs_6a
        brbs 6, brbs_6b
        nop
        brbs_6b:
        brbc_6a: brbc 6, brbc_6a
        brbc 6, brbc_6b
        nop
        brbc_6b:
        brbs_7a: brbs 7, brbs_7a
        brbs 7, brbs_7b
        nop
        brbs_7b:
        brbc_7a: brbc 7, brbc_7a
        brbc 7, brbc_7b
        nop
        brbc_7b:
    }
#endif
    return 0;
}
