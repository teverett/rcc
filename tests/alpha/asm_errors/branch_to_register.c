// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a label
// rcc rejects this asm block: a branch whose target is a register.
int main() {
#if defined(__alpha__)
    asm {
        nop
        beq t0,t1
        nop
    }
#endif
    return 0;
}
