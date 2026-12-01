// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'sethi'
// rcc rejects this asm block: a SPARC instruction.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        sethi 1,r3
        nop
    Pdone:
    }
#endif
    return 0;
}
