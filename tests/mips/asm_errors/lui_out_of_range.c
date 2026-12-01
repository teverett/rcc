// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lui' immediate 65536 out of 0..65535
// rcc rejects this asm block: a lui immediate above 16 bits.
int x;
int main() {
#if defined(__R10000__)
    asm {
        lui t0,65536
        nop
    }
#endif
    return 0;
}
