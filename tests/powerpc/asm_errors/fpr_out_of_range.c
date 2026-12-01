// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown register 'f32'
// rcc rejects this asm block: an FPR number past f31.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        fadd f1,f2,f32
        nop
    Pdone:
    }
#endif
    return 0;
}
