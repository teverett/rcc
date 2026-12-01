// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'isync' takes 0 operands, not 1
// rcc rejects this asm block: an operand on an instruction that takes none.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        isync r3
        nop
    Pdone:
    }
#endif
    return 0;
}
