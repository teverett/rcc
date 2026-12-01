// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'addiu'
// rcc rejects this asm block: a MIPS instruction.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        addiu %o1,%o2,4
    }
#endif
    return 0;
}
