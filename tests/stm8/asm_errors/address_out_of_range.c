// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: is out of range 0-0xFFFF
// rcc rejects this asm block: a long address is 16-bit.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld a,$10000
        nop
    }
#endif
    return 0;
}
