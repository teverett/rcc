// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: invalid suffix 'l' on 'mov'
// rcc rejects this asm block: 'movl' isn't an ARM instruction (use movw/movt).
int main() {
#if defined(__STM32__)
    asm {
        movl 5, r0
    }
#endif
    return 0;
}
