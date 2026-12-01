// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: isn't in 0..255
// TARGET: 8086
// rcc rejects this asm block (in port too large).
int main() {
#if defined(__8086__)
    asm {
        nop
        in al, 0x100
    }
#endif
    return 0;
}
