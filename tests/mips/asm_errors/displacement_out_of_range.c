// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: displacement 32768 out of -32768..32767
// rcc rejects this asm block: a load displacement above 32767.
int x;
int main() {
#if defined(__R10000__)
    asm {
        lw t0,32768(t1)
        nop
    }
#endif
    return 0;
}
