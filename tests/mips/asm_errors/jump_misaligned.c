// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'j' target must be a word address
// rcc rejects this asm block: a jump to an address that isn't a multiple of 4.
int x;
int main() {
#if defined(__R10000__)
    asm {
        j 0x80000102
        nop
        nop
    }
#endif
    return 0;
}
