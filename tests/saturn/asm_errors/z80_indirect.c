// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'ld' needs a '[...]' memory operand
// EXPECT_ERROR_TEXT: in 'ld a, (hl)'
// rcc rejects this asm block: a Z80 (hl) operand is not a memory reference here.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        ld a, (hl)
    }
#endif
    return 0;
}
