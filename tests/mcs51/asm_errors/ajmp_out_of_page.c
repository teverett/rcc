// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: is outside the 2K page of the next instruction
// EXPECT_ERROR_TEXT: in 'ajmp 0x800'
// rcc rejects this asm block: AJMP only reaches its own 2K page.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        ajmp 0x800
        nop
    }
#endif
    return 0;
}
