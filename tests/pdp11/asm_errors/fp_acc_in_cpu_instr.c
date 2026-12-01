// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can't use FP accumulator
// rcc rejects this asm block: MOV can't name an FP accumulator.
int main() {
#if defined(__PDP11__)
    asm {
        mov ac0,r1
    }
#endif
    return 0;
}
