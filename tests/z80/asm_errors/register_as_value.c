// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jp': 'hl' is a register; this operand must be an address
// rcc rejects this asm block: a register where an address belongs.
int main() {
#if defined(__Z80__)
    asm {
        nop
        jp hl
        nop
    }
#endif
    return 0;
}
