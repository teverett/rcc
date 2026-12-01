// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: number '0x100000000' doesn't fit in 32 bits
// EXPECT_ERROR_TEXT: in 'mov a, 0x100000000'
// rcc rejects this asm block: registers and immediates are 32 bits.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        mov a, 0x100000000
    }
#endif
    return 0;
}
