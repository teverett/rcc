// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld': value 256 doesn't fit in a byte (-128..255)
// rcc rejects this asm block: an 8-bit immediate out of range.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld a, 256
        nop
    }
#endif
    return 0;
}
