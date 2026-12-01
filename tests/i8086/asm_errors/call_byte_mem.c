// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: not a byte
// TARGET: 8086
// rcc rejects this asm block (call byte mem).
int main() {
#if defined(__8086__)
    asm {
        nop
        call byte [bx]
    }
#endif
    return 0;
}
