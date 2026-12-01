// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'add': operand can't be a memory reference here
// EXPECT_ERROR_TEXT: in 'add a, [d1+4]'
// rcc rejects this asm block: only ld/ldb/ldh read memory; add has no memory source.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        add a, [d1+4]
    }
#endif
    return 0;
}
