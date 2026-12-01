// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'pushl'
// rcc rejects this asm block: an x86 instruction.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        pushl %o1
    }
#endif
    return 0;
}
