// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: out of short (-128..127) range
// TARGET: 8086
// rcc rejects this asm block (jmp short out of range).
int main() {
#if defined(__8086__)
    asm {
        nop
        jmp short L687
        times (200) db 0
        L687:
    }
#endif
    return 0;
}
