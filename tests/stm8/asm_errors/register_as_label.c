// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'x' is a register name and can't be a label
// rcc rejects this asm block: register names are reserved.
int main() {
#if defined(__STM8__)
    asm {
        nop
        x: nop
        nop
    }
#endif
    return 0;
}
