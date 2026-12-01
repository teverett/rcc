// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 80386-or-later instruction
// TARGET: 8086
// rcc rejects this asm block (pushad 80386).
int main() {
#if defined(__8086__)
    asm {
        nop
        pushad
    }
#endif
    return 0;
}
