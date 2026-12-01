// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'svc' operand 1 value 256 is out of range 0..255
// rcc rejects this asm block: SVC takes an 8-bit immediate.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        svc 256
        nop
    }
#endif
    return 0;
}
