// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: out of 0..16383
// rcc rejects this asm block: a jump hint wider than 14 bits.
int main() {
#if defined(__alpha__)
    asm {
        nop
        jsr ra,(t12),16384
        nop
    }
#endif
    return 0;
}
