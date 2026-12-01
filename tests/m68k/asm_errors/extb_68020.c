// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'extb' is a 68020 instruction, not part of the 68000
// rcc rejects this asm block: EXTB is a 68020 instruction.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        extb.l d0
    }
#endif
    return 0;
}
