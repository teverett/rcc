// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: isn't in 0..255
// TARGET: 8086
// rcc rejects this asm block (int vector too large).
int main() {
#if defined(__8086__)
    asm {
        nop
        int 256
    }
#endif
    return 0;
}
