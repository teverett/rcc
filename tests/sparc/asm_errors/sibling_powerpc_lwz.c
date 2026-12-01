// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'lwz'
// rcc rejects this asm block: a PowerPC instruction.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        lwz %o1,4(%o2)
    }
#endif
    return 0;
}
