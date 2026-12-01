// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: word-sized only
// TARGET: 8086
// rcc rejects this asm block (push byte mem).
int main() {
#if defined(__8086__)
    asm {
        nop
        push byte [bx]
    }
#endif
    return 0;
}
