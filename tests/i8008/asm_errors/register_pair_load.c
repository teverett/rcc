// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'lxi'
// rcc rejects this asm block: LXI is an 8080 addition; the 8008 has no register-pair instructions.
int main() {
#if defined(__8008__)
    asm {
        hlt
        lxi h, 5
        hlt
    }
#endif
    return 0;
}
