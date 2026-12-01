// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: ld has no such addressing mode
// rcc rejects this asm block: Y-indexed indirect only exists with a short pointer.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld a,([$1234.w],y)
        nop
    }
#endif
    return 0;
}
