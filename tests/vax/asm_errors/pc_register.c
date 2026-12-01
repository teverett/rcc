// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: PC can't be used in register mode
// rcc rejects this asm block: PC in register mode is UNPREDICTABLE.
int main() {
#if defined(__VAX__)
    asm {
        movl pc,r0
    }
#endif
    return 0;
}
