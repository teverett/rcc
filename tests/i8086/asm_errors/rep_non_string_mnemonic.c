// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: only repeats a string instruction
// TARGET: 8086
// rcc rejects this asm block (rep non-string mnemonic).
int main() {
#if defined(__8086__)
    asm {
        nop
        rep nop
    }
#endif
    return 0;
}
