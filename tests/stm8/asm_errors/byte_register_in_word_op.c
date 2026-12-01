// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: incw has no such addressing mode
// rcc rejects this asm block: INCW only takes X or Y.
int main() {
#if defined(__STM8__)
    asm {
        nop
        incw a
        nop
    }
#endif
    return 0;
}
