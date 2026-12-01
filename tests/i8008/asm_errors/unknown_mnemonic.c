// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: no such instruction.
int main() {
#if defined(__8008__)
    asm {
        hlt
        frob
        hlt
    }
#endif
    return 0;
}
