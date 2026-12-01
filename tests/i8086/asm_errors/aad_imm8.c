// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'aad' takes no operands
// TARGET: 8086
// rcc rejects this asm block (aad imm8).
int main() {
#if defined(__8086__)
    asm {
        nop
        aad 16
    }
#endif
    return 0;
}
