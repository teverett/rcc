// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: doesn't fit in 8 bits
// TARGET: 8086
// rcc rejects this asm block (db too large).
int main() {
#if defined(__8086__)
    asm {
        nop
        db 300
    }
#endif
    return 0;
}
