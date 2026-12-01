// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: alternate-space access has no immediate offset
// rcc rejects this asm block: an immediate offset in an alternate-space address.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        lda [%o1+4],0x20,%o0
    }
#endif
    return 0;
}
