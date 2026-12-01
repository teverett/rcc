// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'elpm' isn't available on the ATmega328P
// rcc rejects this asm block: elpm needs RAMPZ (more than 64 KB flash).
int main() {
#if defined(__AVR__)
    asm {
        nop
        elpm r0, (r30)
        nop
    }
#endif
    return 0;
}
