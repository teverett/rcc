// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bracketed operands aren't part of this target's dialect
// rcc rejects this asm block: the dialect spells pointers (r26), not [r26].
int main() {
#if defined(__AVR__)
    asm {
        nop
        ld r0, [r26]
        nop
    }
#endif
    return 0;
}
