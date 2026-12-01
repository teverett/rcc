// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: an instruction the STM8 doesn't have.
int main() {
#if defined(__STM8__)
    asm {
        nop
        frob a
        nop
    }
#endif
    return 0;
}
