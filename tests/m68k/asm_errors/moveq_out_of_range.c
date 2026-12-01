// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: moveq value 200 out of range -128..127
// rcc rejects this asm block: MOVEQ's immediate is a signed byte.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        moveq #200,d0
    }
#endif
    return 0;
}
