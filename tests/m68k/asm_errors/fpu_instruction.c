// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'fmove' is a 68881/68882 FPU instruction
// rcc rejects this asm block: the 68000 has no FPU.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        fmove.l d0,fp0
    }
#endif
    return 0;
}
