// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld': value 65536 doesn't fit in 16 bits (-32768..65535)
// rcc rejects this asm block: a 16-bit immediate out of range.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld hl, 65536
        nop
    }
#endif
    return 0;
}
