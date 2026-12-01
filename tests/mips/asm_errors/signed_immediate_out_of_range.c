// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addiu' immediate 32768 out of -32768..32767
// rcc rejects this asm block: an addiu immediate above 32767.
int x;
int main() {
#if defined(__R10000__)
    asm {
        addiu t0,t1,32768
        nop
    }
#endif
    return 0;
}
