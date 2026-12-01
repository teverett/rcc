// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: use 'dw' for a data word
// rcc rejects this asm block: A bare number isn't an instruction.
int main() {
#if defined(__PDP10__)
    asm {
        0777
    }
#endif
    return 0;
}
