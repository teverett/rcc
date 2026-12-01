// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unsupported instruction 'addu'
// TARGET: 8086
// rcc rejects this asm block (addu MIPS).
int main() {
#if defined(__8086__)
    asm {
        nop
        addu $t0, $t1, $t2
    }
#endif
    return 0;
}
