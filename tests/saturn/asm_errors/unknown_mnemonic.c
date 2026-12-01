// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unknown instruction 'frob'
// EXPECT_ERROR_TEXT: in 'frob a, c'
// rcc rejects this asm block: frob is not an instruction.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        frob a, c
    }
#endif
    return 0;
}
