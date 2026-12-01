// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: accumulator 16 out of range
// rcc rejects this asm block: 020 octal is accumulator 16.
int main() {
#if defined(__PDP10__)
    asm {
        move 020,0100
    }
#endif
    return 0;
}
