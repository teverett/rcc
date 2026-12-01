// AVR two-register arithmetic, logic, compare and move.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x0E0F 0x0DF0 0x0D15 0x1E0F 0x1DF0 0x1D15 0x1A0F 0x19F0 0x1915 0x0A0F 0x09F0 0x0915
// EXPECT_WORDS: 0x220F 0x21F0 0x2115 0x2A0F 0x29F0 0x2915 0x260F 0x25F0 0x2515 0x160F 0x15F0 0x1515
// EXPECT_WORDS: 0x060F 0x05F0 0x0515 0x120F 0x11F0 0x1115 0x2E0F 0x2DF0 0x2D15
int main() {
#if defined(__AVR__)
    asm {
        add r0, r31
        add r31, r0
        add r17, r5
        adc r0, r31
        adc r31, r0
        adc r17, r5
        sub r0, r31
        sub r31, r0
        sub r17, r5
        sbc r0, r31
        sbc r31, r0
        sbc r17, r5
        and r0, r31
        and r31, r0
        and r17, r5
        or r0, r31
        or r31, r0
        or r17, r5
        eor r0, r31
        eor r31, r0
        eor r17, r5
        cp r0, r31
        cp r31, r0
        cp r17, r5
        cpc r0, r31
        cpc r31, r0
        cpc r17, r5
        cpse r0, r31
        cpse r31, r0
        cpse r17, r5
        mov r0, r31
        mov r31, r0
        mov r17, r5
    }
#endif
    return 0;
}
