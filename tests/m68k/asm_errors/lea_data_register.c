// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'lea' needs an address register as its destination, not 'd1'
// rcc rejects this asm block: LEA only loads an address register.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        lea (a0),d1
    }
#endif
    return 0;
}
