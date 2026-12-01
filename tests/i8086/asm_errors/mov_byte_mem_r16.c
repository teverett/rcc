// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: operand sizes don't match
// TARGET: 8086
// rcc rejects this asm block (mov byte mem,r16).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov byte [bx], ax
    }
#endif
    return 0;
}
