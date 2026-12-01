// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be an address ('[rn...]' or a label), not 'r1'
// rcc rejects this asm block: a load needs a bracketed address or a label, not a bare register.
int main() {
#if defined(__STM32__)
    asm {
        nop
        ldr r0, r1
        nop
    }
#endif
    return 0;
}
