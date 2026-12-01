// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: only has a post-indexed form
// rcc rejects this asm block: ldrt only has post-indexed forms.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ldrt r0, [r1+4]
        nop
    }
#endif
    return 0;
}
