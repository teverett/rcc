// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'move' can't use an immediate ('#5') as its destination
// rcc rejects this asm block: MOVE can't write to an immediate.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        moveq #1,d0
        move.l d0,#5
    }
#endif
    return 0;
}
