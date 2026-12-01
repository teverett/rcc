// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'cbz' operand 1 must be a low register (r0-r7)
// rcc rejects this asm block: CBZ only encodes r0-r7.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        cbz r8, done
        done:
        nop
    }
#endif
    return 0;
}
