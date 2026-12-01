// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: inc has no such addressing mode
// rcc rejects this asm block: INC never takes X.
int main() {
#if defined(__STM8__)
    asm {
        nop
        inc x
        nop
    }
#endif
    return 0;
}
