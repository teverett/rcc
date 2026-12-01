// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: takes an optional byte count
// TARGET: 8086
// rcc rejects this asm block (ret register).
int main() {
#if defined(__8086__)
    asm {
        nop
        ret ax
    }
#endif
    return 0;
}
