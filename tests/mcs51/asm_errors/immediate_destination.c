// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: an immediate can't be a destination
// EXPECT_ERROR_TEXT: in 'mov #5, a'
// rcc rejects this asm block: an immediate is a source only.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        mov #5, a
        nop
    }
#endif
    return 0;
}
