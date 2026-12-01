// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'jal'
// rcc rejects this asm block: a MIPS jump.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        jal Pdone
        nop
    Pdone:
    }
#endif
    return 0;
}
