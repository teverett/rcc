// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: only X (r26), Y (r28) or Z (r30) can be used for indirect addressing
// rcc rejects this asm block: r27 is not a pointer register.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ld r0, (r27)
        nop
    }
#endif
    return 0;
}
