// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'beq' target must be a label
// rcc rejects this asm block: a numeric branch target.
int x;
int main() {
#if defined(__R10000__)
    asm {
        beq t0,t1,8
        nop
        nop
    }
#endif
    return 0;
}
