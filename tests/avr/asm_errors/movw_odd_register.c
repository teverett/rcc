// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movw': registers must be even-numbered
// rcc rejects this asm block: movw copies whole register pairs.
int main() {
#if defined(__AVR__)
    asm {
        nop
        movw r1, r2
        nop
    }
#endif
    return 0;
}
