// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: only Y (r28) or Z (r30) support a displacement
// rcc rejects this asm block: X has no displacement form.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ldd r0, 1(r26)
        nop
    }
#endif
    return 0;
}
