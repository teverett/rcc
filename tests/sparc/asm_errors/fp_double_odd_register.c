// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'faddd' needs an even (double) register, not %f1
// rcc rejects this asm block: a double-precision op on an odd register.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        faddd %f1,%f2,%f4
    }
#endif
    return 0;
}
