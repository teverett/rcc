// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sethi' constant 4194304 out of 0..4194303
// rcc rejects this asm block: a SETHI constant wider than 22 bits.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        sethi 0x400000,%o0
    }
#endif
    return 0;
}
