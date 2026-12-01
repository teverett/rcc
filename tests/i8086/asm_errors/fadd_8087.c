// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 8087/80287 coprocessor instruction
// TARGET: 8086
// rcc rejects this asm block (fadd 8087).
int main() {
#if defined(__8086__)
    asm {
        nop
        fadd
    }
#endif
    return 0;
}
