// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: code 1024 out of 0..1023
// rcc rejects this asm block: a teq code above 10 bits.
int x;
int main() {
#if defined(__R10000__)
    asm {
        teq t0,t1,1024
        nop
    }
#endif
    return 0;
}
