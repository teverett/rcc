// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: isn't a segment register
// TARGET: 8086
// rcc rejects this asm block (mov bad segment override).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax, bx:[si]
    }
#endif
    return 0;
}
