// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'rnp'
// rcc rejects this asm block: NP isn't a condition code (the 8080 spells it RP/RM).
int main() {
#if defined(__8080__)
    asm {
        nop
        rnp
        nop
    }
#endif
    return 0;
}
