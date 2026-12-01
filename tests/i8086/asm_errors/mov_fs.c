// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'fs' is an 80386 register
// TARGET: 8086
// rcc rejects this asm block (mov fs).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov fs, ax
    }
#endif
    return 0;
}
