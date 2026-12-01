// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'brne': target out of range (-64..63 words)
// rcc rejects this asm block: a conditional branch reaches only 64 words either way.
int main() {
#if defined(__AVR__)
    asm {
        brne_far = 0x400
        brne brne_far
        nop
    }
#endif
    return 0;
}
