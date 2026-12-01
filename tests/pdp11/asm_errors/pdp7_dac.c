// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'dac'
// rcc rejects this asm block: DAC is the PDP-7's.
int main() {
#if defined(__PDP11__)
    asm {
        dac 100
    }
#endif
    return 0;
}
