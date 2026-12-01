// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: %hi(...) only fits sethi's 22-bit field
// rcc rejects this asm block: %hi in a 13-bit immediate field.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        add %o1,%hi(4096),%o0
    }
#endif
    return 0;
}
