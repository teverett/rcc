// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: Zilog writes 'sub s', with 'a' implied
// rcc rejects this asm block: SUB with an explicit A.
int main() {
#if defined(__Z80__)
    asm {
        nop
        sub a, b
        nop
    }
#endif
    return 0;
}
