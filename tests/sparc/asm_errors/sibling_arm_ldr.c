// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'ldr'
// rcc rejects this asm block: an ARM instruction.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ldr %o1,[%o2]
    }
#endif
    return 0;
}
