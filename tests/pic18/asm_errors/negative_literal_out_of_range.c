// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addlw': literal -129 doesn't fit in a byte
// EXPECT_ERROR_TEXT: in 'addlw -129'
// rcc rejects this asm block: a literal is one byte.
int main() {
#if defined(__PIC18__)
    asm {
        addlw -129
        nop
    }
#endif
    return 0;
}
