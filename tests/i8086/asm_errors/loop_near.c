// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'loop' is short only
// TARGET: 8086
// rcc rejects this asm block (loop near).
int main() {
#if defined(__8086__)
    asm {
        nop
        loop near L669
        L669:
    }
#endif
    return 0;
}
