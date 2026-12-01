// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unknown instruction 'movl'
// EXPECT_ERROR_TEXT: in 'movl a, c'
// rcc rejects this asm block: an x86 instruction.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        movl a, c
    }
#endif
    return 0;
}
