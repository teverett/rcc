// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: isn't a Z80 operand form
// rcc rejects this asm block: an x86 size word.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld a, byte [hl]
        nop
    }
#endif
    return 0;
}
