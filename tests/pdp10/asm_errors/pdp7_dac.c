// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'dac'
// rcc rejects this asm block: DAC is the PDP-7's deposit-accumulator; the PDP-10 uses MOVEM.
int main() {
#if defined(__PDP10__)
    asm {
        dac 0100
    }
#endif
    return 0;
}
