// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'eicall' isn't available on the ATmega328P
// rcc rejects this asm block: eicall needs EIND (more than 128 KB flash).
int main() {
#if defined(__AVR__)
    asm {
        nop
        eicall
        nop
    }
#endif
    return 0;
}
