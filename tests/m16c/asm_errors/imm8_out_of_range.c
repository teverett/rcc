// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: immediate 300 is out of range (-128..255)
// rcc rejects this asm block: #IMM8 is -128..255.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.b 300,r0l
        nop
    }
#endif
    return 0;
}
