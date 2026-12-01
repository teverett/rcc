// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: immediate 256 doesn't fit in 8 bits
// EXPECT_ERROR_TEXT: in 'mov a, #256'
// rcc rejects this asm block: an 8-bit immediate tops out at 255.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        mov a, #256
        nop
    }
#endif
    return 0;
}
