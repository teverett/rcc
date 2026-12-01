// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'y' is a register name and can't be defined as a symbol
// rcc rejects this asm block: a, x and y are register names.
int main() {
#if defined(__65C02__)
    asm {
        y: nop
    }
#endif
    return 0;
}
