// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: can't combine an index-register half with h, l or [hl]
// rcc rejects this asm block: mixing H with IXH.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld h, ixh
        nop
    }
#endif
    return 0;
}
