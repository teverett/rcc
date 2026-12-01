// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'nop' can't appear after 'ramorg'
// rcc rejects this asm block: after 'ramorg' only RAM reservations may follow, not instructions.
int main() {
#if defined(__STM32__)
    asm {
        nop
        ramorg 0x20000000
        nop
    }
#endif
    return 0;
}
