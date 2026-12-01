// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: undefined symbol 'nowhere'
// TARGET: 8086
// rcc rejects this asm block (mov undefined symbol).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax, nowhere
    }
#endif
    return 0;
}
