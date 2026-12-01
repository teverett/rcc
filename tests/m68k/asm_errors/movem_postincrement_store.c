// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'movem' can't use (An)+ ('(a0)+') as its destination
// rcc rejects this asm block: MOVEM to memory can't use (An)+.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        movem.l d0-d3,(a0)+
    }
#endif
    return 0;
}
