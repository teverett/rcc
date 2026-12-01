// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'int' vector 64 is out of range (0..63)
// rcc rejects this asm block: INT #IMM is 0..63.
int main() {
#if defined(__M16C__)
    asm {
        nop
        int 64
        nop
    }
#endif
    return 0;
}
