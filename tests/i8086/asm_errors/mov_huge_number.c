// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: is too large
// TARGET: 8086
// rcc rejects this asm block (mov huge number).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax, 99999999999999999999999
    }
#endif
    return 0;
}
