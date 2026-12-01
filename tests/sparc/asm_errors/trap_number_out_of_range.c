// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: software trap number 128 out of 0..127
// rcc rejects this asm block: a software trap number above 127.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ta 128
    }
#endif
    return 0;
}
