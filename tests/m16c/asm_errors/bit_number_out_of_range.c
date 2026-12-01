// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bit number 8 is out of range (0..7)
// rcc rejects this asm block: a byte has bits 0-7.
int main() {
#if defined(__M16C__)
    asm {
        nop
        bset 8,[sb+1]
        nop
    }
#endif
    return 0;
}
