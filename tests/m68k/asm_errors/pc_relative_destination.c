// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'add' can't use d16(PC) ('8(pc)') as its destination
// rcc rejects this asm block: ADD can't write through a PC-relative operand.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        add.w d0,8(pc)
    }
#endif
    return 0;
}
