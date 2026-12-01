// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: needs a memory operand d(rA)
// rcc rejects this asm block: a register where d(rA) belongs.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        lwz r3,r4
        nop
    Pdone:
    }
#endif
    return 0;
}
