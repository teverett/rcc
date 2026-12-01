// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: address space identifier 256 out of 0..255
// rcc rejects this asm block: an ASI above 255.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        lda [%o1],256,%o0
    }
#endif
    return 0;
}
