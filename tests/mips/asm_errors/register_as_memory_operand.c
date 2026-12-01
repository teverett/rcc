// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lw' needs a memory operand 'disp(base)'
// rcc rejects this asm block: a bare register where disp(base) goes.
int x;
int main() {
#if defined(__R10000__)
    asm {
        lw t0,t1
        nop
    }
#endif
    return 0;
}
