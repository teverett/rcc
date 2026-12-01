// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: short branch displacement
// rcc rejects this asm block: BRA.S reaches -128..127 bytes.
int main() {
#ifdef __MC68328__
    asm {
        bra.s far
        ds.b 300
        far:
    }
#endif
    return 0;
}
