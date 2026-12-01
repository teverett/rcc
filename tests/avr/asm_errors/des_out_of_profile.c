// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'des' isn't available on the ATmega328P
// rcc rejects this asm block: des is XMEGA-only.
int main() {
#if defined(__AVR__)
    asm {
        nop
        des 3
        nop
    }
#endif
    return 0;
}
