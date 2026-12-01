// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addiu' immediate must be a constant, not an address
// rcc rejects this asm block: a label as an addiu immediate.
int x;
int main() {
#if defined(__R10000__)
    asm {
        addiu t0,t0,g_x
        nop
    }
#endif
    return 0;
}
