// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'mflr'
// rcc rejects this asm block: a PowerPC instruction.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        mflr %o1
    }
#endif
    return 0;
}
