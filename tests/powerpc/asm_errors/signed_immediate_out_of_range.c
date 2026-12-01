// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: immediate 32768 out of -32768..32767
// rcc rejects this asm block: a SIMM past 32767.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        addi r3,r4,32768
        nop
    Pdone:
    }
#endif
    return 0;
}
