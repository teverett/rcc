// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: out of -32768..32767
// rcc rejects this asm block: a memory displacement above 32767.
int main() {
#if defined(__alpha__)
    asm {
        nop
        ldq t0,32768(t1)
        nop
    }
#endif
    return 0;
}
