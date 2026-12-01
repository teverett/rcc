// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldir' takes no operand
// rcc rejects this asm block: an operand on an instruction that takes none.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ldir 5
        nop
    }
#endif
    return 0;
}
