// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: shift count register must be cl
// TARGET: 8086
// rcc rejects this asm block (shl count register not cl).
int main() {
#if defined(__8086__)
    asm {
        nop
        shl ax, dl
    }
#endif
    return 0;
}
