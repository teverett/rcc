// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bit number '3' must be an immediate #0..#7
// rcc rejects this asm block: the bit number is an immediate.
int main() {
#if defined(__STM8__)
    asm {
        nop
        bset $1234,3
        nop
    }
#endif
    return 0;
}
