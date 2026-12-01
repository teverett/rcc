// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'move.w'
// rcc rejects this asm block: MOVE.W is the 68000's.
int main() {
#if defined(__PDP11__)
    asm {
        move.w d0,d1
    }
#endif
    return 0;
}
