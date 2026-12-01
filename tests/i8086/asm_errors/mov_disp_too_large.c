// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: doesn't fit in 16 bits
// TARGET: 8086
// rcc rejects this asm block (mov disp too large).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax, [bx+0x12345]
    }
#endif
    return 0;
}
