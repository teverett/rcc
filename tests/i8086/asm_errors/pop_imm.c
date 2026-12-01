// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'pop' needs a register
// TARGET: 8086
// rcc rejects this asm block (pop imm).
int main() {
#if defined(__8086__)
    asm {
        nop
        pop 5
    }
#endif
    return 0;
}
