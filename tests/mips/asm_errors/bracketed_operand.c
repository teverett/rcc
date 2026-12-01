// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bracketed operands aren't MIPS syntax
// rcc rejects this asm block: x86-style brackets.
int x;
int main() {
#if defined(__R10000__)
    asm {
        lw t0,[t1]
        nop
    }
#endif
    return 0;
}
