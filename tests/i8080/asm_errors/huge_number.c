// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: number '99999999999999999999' is too large
// rcc rejects this asm block: the number overflows.
int main() {
#if defined(__8080__)
    asm {
        nop
        lxi h, 99999999999999999999
        nop
    }
#endif
    return 0;
}
