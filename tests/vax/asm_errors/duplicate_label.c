// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: defined more than once
// rcc rejects this asm block: the label is defined twice.
int main() {
#if defined(__VAX__)
    asm {
        here: nop
        here: nop
    }
#endif
    return 0;
}
