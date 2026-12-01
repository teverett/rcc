// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'rtn' takes 0 operands, got 1
// EXPECT_ERROR_TEXT: in 'rtn 4'
// rcc rejects this asm block: rtn has no operand.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        rtn 4
    }
#endif
    return 0;
}
