// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: an offset must go inside the %hi(...)/%lo(...) parentheses
// rcc rejects this asm block: an offset outside %lo().
int x;
int main() {
#if defined(__SPARC__)
    asm {
        or %o1,%lo(4)+4,%o1
    }
#endif
    return 0;
}
