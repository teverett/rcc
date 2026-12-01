// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'cv'
// rcc rejects this asm block: the 8080 has no overflow condition (V).
int main() {
#if defined(__8080__)
    asm {
        nop
        cv 0x100
        nop
    }
#endif
    return 0;
}
