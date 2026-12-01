// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown size suffix '.q' on 'move'
// rcc rejects this asm block: an unknown size suffix.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        move.q d0,d1
    }
#endif
    return 0;
}
