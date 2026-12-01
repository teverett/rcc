// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'cmp' takes 2 operands, got 1
// EXPECT_ERROR_TEXT: in 'cmp a'
// rcc rejects this asm block: cmp compares two operands.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        cmp a
    }
#endif
    return 0;
}
