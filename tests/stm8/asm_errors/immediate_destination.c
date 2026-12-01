// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: ld has no such addressing mode
// rcc rejects this asm block: an immediate can't be a destination.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld #$10,a
        nop
    }
#endif
    return 0;
}
