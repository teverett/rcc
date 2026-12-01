// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: takes 1 operand
// rcc rejects this asm block: CLR has one operand.
int main() {
#if defined(__PDP11__)
    asm {
        clr r1,r2
    }
#endif
    return 0;
}
