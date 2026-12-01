// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'swap' can't take a .l size
// rcc rejects this asm block: SWAP has no size other than .w.
int main() {
#ifdef __MC68328__
    asm {
        swap.l d3
    }
#endif
    return 0;
}
