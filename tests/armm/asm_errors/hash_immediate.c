// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: token recognition error at: '#'
// rcc rejects this asm block: UAL's '#' prefix is spelled as a bare number here.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        movs r0, #1
        nop
    }
#endif
    return 0;
}
