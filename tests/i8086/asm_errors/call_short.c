// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'call' has no short form
// TARGET: 8086
// rcc rejects this asm block (call short).
int main() {
#if defined(__8086__)
    asm {
        nop
        call short 0
    }
#endif
    return 0;
}
