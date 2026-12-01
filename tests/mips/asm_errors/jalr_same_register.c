// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jalr' with rd == rs isn't restartable
// rcc rejects this asm block: jalr with rd == rs.
int x;
int main() {
#if defined(__R10000__)
    asm {
        jalr t0,t0
        nop
        nop
    }
#endif
    return 0;
}
