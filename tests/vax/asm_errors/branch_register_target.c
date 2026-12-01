// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: must be a plain label
// rcc rejects this asm block: a branch target is a label.
int main() {
#if defined(__VAX__)
    asm {
        bneq r1
    }
#endif
    return 0;
}
