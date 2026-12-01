// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sal' operand can't be signed
// rcc rejects this asm block: shift counts are unsigned.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        sal -1
        hlt
    }
#endif
    return 0;
}
