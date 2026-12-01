// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: value '#256' (256) is out of range -128..255
// rcc rejects this asm block: an 8-bit immediate.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld a,#256
        nop
    }
#endif
    return 0;
}
