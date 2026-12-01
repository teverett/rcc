// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: port must be a number 0..255 or dx
// TARGET: 8086
// rcc rejects this asm block (out port register not dx).
int main() {
#if defined(__8086__)
    asm {
        nop
        out cx, al
    }
#endif
    return 0;
}
