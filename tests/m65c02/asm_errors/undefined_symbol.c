// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: An undefined symbol is an error in a whole-program raw link.
int main() {
#if defined(__65C02__)
    asm {
        jmp nowhere
    }
#endif
    return 0;
}
