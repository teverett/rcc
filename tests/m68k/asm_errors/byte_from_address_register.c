// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'move.b' can't read an address register
// rcc rejects this asm block: a byte MOVE can't read an address register.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        move.b a0,d0
    }
#endif
    return 0;
}
