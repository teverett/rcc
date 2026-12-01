// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'move from ccr' is a 68010 instruction
// rcc rejects this asm block: MOVE from CCR arrived with the 68010.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        move.w ccr,d0
    }
#endif
    return 0;
}
