// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'muls.l' is a 68020 instruction
// rcc rejects this asm block: MULS.L is a 68020 instruction.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        muls.l d0,d1
    }
#endif
    return 0;
}
