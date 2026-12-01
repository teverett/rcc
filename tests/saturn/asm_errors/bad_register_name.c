// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: needs a register operand (a, b, c, d0 or d1), not 'e'
// EXPECT_ERROR_TEXT: in 'mov e, a'
// rcc rejects this asm block: e is not one of this target's registers.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        mov e, a
    }
#endif
    return 0;
}
