// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: token recognition error at: '{'
// rcc rejects this asm block: register lists are written without braces.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        push {r4, lr
        nop
    }
#endif
    return 0;
}
