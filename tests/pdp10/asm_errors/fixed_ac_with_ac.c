// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: takes at most one operand
// rcc rejects this asm block: HALT fixes the AC field (JRST 4,).
int main() {
#if defined(__PDP10__)
    asm {
        halt 1,0100
    }
#endif
    return 0;
}
