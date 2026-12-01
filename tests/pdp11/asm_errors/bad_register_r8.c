// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: undefined symbol 'r8'
// rcc rejects this asm block: There is no R8.
int main() {
#if defined(__PDP11__)
    asm {
        mov r8,r0
    }
#endif
    return 0;
}
