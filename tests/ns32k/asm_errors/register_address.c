// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: a register has no address
// rcc rejects this asm block: JUMP needs a memory operand, not a register.
int main() {
#if defined(__NS32K__)
    asm {
        nop
        jump r0
    }
#endif
    return 0;
}
