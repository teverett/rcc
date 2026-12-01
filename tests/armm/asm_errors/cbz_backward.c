// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'cbz' target 'back' is out of range (0..126 bytes forward)
// rcc rejects this asm block: CBZ only branches forward.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        back: nop
        cbz r0, back
        nop
    }
#endif
    return 0;
}
