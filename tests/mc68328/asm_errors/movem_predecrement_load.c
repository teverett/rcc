// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'movem' can't use -(An) ('-(a2)') as its source
// rcc rejects this asm block: MOVEM loads don't take -(An).
int main() {
#ifdef __MC68328__
    asm {
        movem.l -(a2),d0-d3
    }
#endif
    return 0;
}
