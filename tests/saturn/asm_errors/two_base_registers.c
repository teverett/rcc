// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: a memory operand takes at most one base register
// EXPECT_ERROR_TEXT: in 'ld a, [d0+d1]'
// rcc rejects this asm block: an address has at most one base register.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        ld a, [d0+d1]
    }
#endif
    return 0;
}
