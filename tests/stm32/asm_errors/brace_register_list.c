// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: token recognition error at: '{'
// rcc rejects this asm block: register lists are written without braces.
int main() {
#if defined(__STM32__)
    asm {
        nop
        push {r4, lr
        nop
    }
#endif
    return 0;
}
