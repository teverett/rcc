// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: byte address 48 isn't bit-addressable
// EXPECT_ERROR_TEXT: in 'setb 0x30.0'
// rcc rejects this asm block: only 0x20-0x2F and SFRs at multiples of 8 are bit-addressable.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        setb 0x30.0
        nop
    }
#endif
    return 0;
}
