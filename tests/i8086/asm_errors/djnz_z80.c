// EXPECT_ERROR_LINE: 10
// EXPECT_ERROR: unsupported instruction 'djnz'
// TARGET: 8086
// rcc rejects this asm block (djnz Z80).
int main() {
#if defined(__8086__)
    asm {
        nop
        L709:
        djnz L709
    }
#endif
    return 0;
}
