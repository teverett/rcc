// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'li' needs a numeric constant (use 'la' for an address)
// rcc rejects this asm block: li given an address (that's la).
int x;
int main() {
#if defined(__R10000__)
    asm {
        li t0,g_x
        nop
    }
#endif
    return 0;
}
