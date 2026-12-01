// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'strict byte' immediate must be a number
// TARGET: i286
// rcc rejects this asm block (push strict byte too large).
int main() {
#if defined(__8086__)
    asm {
        nop
        push strict byte 200
    }
#endif
    return 0;
}
