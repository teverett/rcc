// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'fsqrtq' needs a quad register (a multiple of 4), not %f2
// rcc rejects this asm block: a quad-precision op on a register not a multiple of 4.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        fsqrtq %f2,%f4
    }
#endif
    return 0;
}
