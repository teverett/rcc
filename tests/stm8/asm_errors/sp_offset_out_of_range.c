// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: is out of range 0-255
// rcc rejects this asm block: SP-indexed offsets are 8-bit.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld a,($100,sp)
        nop
    }
#endif
    return 0;
}
