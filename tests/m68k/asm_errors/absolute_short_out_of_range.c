// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't reachable by a sign-extended 16-bit address
// rcc rejects this asm block: an absolute short address is sign-extended from 16 bits.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        move.w 0x9000.w,d0
    }
#endif
    return 0;
}
