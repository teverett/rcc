// An unknown mnemonic.
// EXPECT_ERROR: unknown instruction 'frob'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        frob 0100
    }
#endif
    return 0;
}
