// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: needs a segment:offset address
// TARGET: 8086
// rcc rejects this asm block (jmp far label).
int main() {
#if defined(__8086__)
    asm {
        nop
        jmp far L667
        L667:
    }
#endif
    return 0;
}
