// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: transfers through al or ax only
// TARGET: 8086
// rcc rejects this asm block (in non-accumulator).
int main() {
#if defined(__8086__)
    asm {
        nop
        in bx, dx
    }
#endif
    return 0;
}
