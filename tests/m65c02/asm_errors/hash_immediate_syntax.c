// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: syntax error
// rcc rejects this asm block: '#' isn't part of the shared asm grammar; immediates are written ldai v.
int main() {
#if defined(__65C02__)
    asm {
        nop
        lda #5
    }
#endif
    return 0;
}
