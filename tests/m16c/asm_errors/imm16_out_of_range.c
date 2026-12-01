// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: immediate 70000 is out of range (-32768..65535)
// rcc rejects this asm block: #IMM16 is -32768..65535.
int main() {
#if defined(__M16C__)
    asm {
        nop
        cmp.w 70000,r0
        nop
    }
#endif
    return 0;
}
