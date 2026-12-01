// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'nop' takes 0 operands, not 1
// rcc rejects this asm block: an operand on NOP.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        nop %o1
    }
#endif
    return 0;
}
