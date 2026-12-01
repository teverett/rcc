// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lpm' reads program memory only through Z (r30)
// rcc rejects this asm block: lpm has no X/Y form.
int main() {
#if defined(__AVR__)
    asm {
        nop
        lpm r0, (r26)
        nop
    }
#endif
    return 0;
}
