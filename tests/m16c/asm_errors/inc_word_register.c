// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'inc.w' only takes a0 or a1
// rcc rejects this asm block: INC.W only exists for A0/A1.
int main() {
#if defined(__M16C__)
    asm {
        nop
        inc.w r0
        nop
    }
#endif
    return 0;
}
