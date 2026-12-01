// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'jnn'
// rcc rejects this asm block: NN isn't one of the eight 8080 condition codes.
int main() {
#if defined(__8080__)
    asm {
        nop
        jnn 0x100
        nop
    }
#endif
    return 0;
}
