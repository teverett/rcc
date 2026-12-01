// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: is an AltiVec instruction
// rcc rejects this asm block: an AltiVec instruction.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        vaddubm 1,2,3
        nop
    Pdone:
    }
#endif
    return 0;
}
