// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be an integer register
// rcc rejects this asm block: a register name the Alpha does not have.
int main() {
#if defined(__alpha__)
    asm {
        nop
        bis r1,t1,t2
        nop
    }
#endif
    return 0;
}
