// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'j' target is outside the current 256 MB region
// rcc rejects this asm block: a j target outside the delay slot's 256 MB region.
int x;
int main() {
#if defined(__R10000__)
    asm {
        j 0x90000000
        nop
        nop
    }
#endif
    return 0;
}
