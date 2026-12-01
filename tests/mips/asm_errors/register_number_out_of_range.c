// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown register '$32'
// rcc rejects this asm block: register $32.
int x;
int main() {
#if defined(__R10000__)
    asm {
        addu t0,t1,$32
        nop
    }
#endif
    return 0;
}
