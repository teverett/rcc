// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: only x and y can index without an offset
// rcc rejects this asm block: (sp) needs an offset.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld a,(sp)
        nop
    }
#endif
    return 0;
}
