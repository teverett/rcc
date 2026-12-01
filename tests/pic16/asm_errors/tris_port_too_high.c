// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'tris': port 8 must be 5, 6 or 7
// EXPECT_ERROR_TEXT: in 'tris 8'
// rcc rejects this asm block: TRIS only reaches ports A-C (f = 5-7).
int main() {
#if defined(__PIC16__)
    asm {
        tris 8
        nop
    }
#endif
    return 0;
}
