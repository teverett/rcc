// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'brbs': SREG bit out of range 0..7
// rcc rejects this asm block: SREG has bits 0-7.
int main() {
#if defined(__AVR__)
    asm {
        sreg_target: nop
        brbs 8, sreg_target
        nop
    }
#endif
    return 0;
}
