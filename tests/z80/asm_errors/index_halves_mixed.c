// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: can't combine ix and iy halves
// rcc rejects this asm block: mixing IX and IY halves.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld ixh, iyl
        nop
    }
#endif
    return 0;
}
