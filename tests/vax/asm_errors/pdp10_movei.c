// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'movei'
// rcc rejects this asm block: MOVEI is a PDP-10 instruction.
int main() {
#if defined(__VAX__)
    asm {
        movei 1,2
    }
#endif
    return 0;
}
