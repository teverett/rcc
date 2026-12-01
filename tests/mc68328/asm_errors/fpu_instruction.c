// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'fsub' is a 68881
// rcc rejects this asm block: the MC68328 has no FPU.
int main() {
#ifdef __MC68328__
    asm {
        fsub fp1,fp2
    }
#endif
    return 0;
}
