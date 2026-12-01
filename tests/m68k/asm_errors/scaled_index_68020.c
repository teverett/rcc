// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: a scaled index ('d1.l*4') is a 68020 addressing mode
// rcc rejects this asm block: a scaled index register is a 68020 addressing mode.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        move.l 4(a0,d1.l*4),d0
    }
#endif
    return 0;
}
