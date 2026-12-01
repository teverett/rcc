// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'loadall' is undocumented
// TARGET: i286
// rcc rejects this asm block (loadall undocumented).
int main() {
#if defined(__8086__)
    asm {
        nop
        loadall
    }
#endif
    return 0;
}
