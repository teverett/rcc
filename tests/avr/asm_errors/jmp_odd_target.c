// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jmp': target must be word-aligned
// rcc rejects this asm block: flash is addressed in 16-bit words.
int main() {
#if defined(__AVR__)
    asm {
        nop
        jmp 0x101
        nop
    }
#endif
    return 0;
}
