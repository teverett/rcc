// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'xch' isn't available on the ATmega328P
// rcc rejects this asm block: xch is XMEGA-only.
int main() {
#if defined(__AVR__)
    asm {
        nop
        xch (r30), r1
        nop
    }
#endif
    return 0;
}
