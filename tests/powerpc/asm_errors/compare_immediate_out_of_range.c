// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: immediate 40000 out of -32768..32767
// rcc rejects this asm block: a cmpwi immediate past 32767.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        cmpwi r3,40000
        nop
    Pdone:
    }
#endif
    return 0;
}
