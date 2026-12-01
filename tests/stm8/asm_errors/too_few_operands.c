// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' needs 2 operands, got 1
// rcc rejects this asm block: LD takes a destination and a source.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld a
        nop
    }
#endif
    return 0;
}
