// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: short branch displacement 300 out of range -128..127
// rcc rejects this asm block: an 8-bit branch displacement can't reach 300 bytes.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        bra.s far
        ds.b 300
    far:
    }
#endif
    return 0;
}
