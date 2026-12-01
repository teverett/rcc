// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'casa' is a SPARC V9 instruction
// rcc rejects this asm block: a SPARC V9 instruction on this V8 target.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        casa [%o1],0x80,%o2,%o3
    }
#endif
    return 0;
}
