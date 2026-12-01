// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: a whole operand in parentheses is Zilog's memory syntax
// rcc rejects this asm block: Zilog's (HL) instead of this dialect's [hl].
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld a, (hl)
        nop
    }
#endif
    return 0;
}
