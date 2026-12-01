// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: takes at most one operand
// rcc rejects this asm block: Extended-instruction words have no AC field.
int main() {
#if defined(__PDP10__)
    asm {
        movslj 1,0
    }
#endif
    return 0;
}
