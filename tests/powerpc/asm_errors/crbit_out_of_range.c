// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: CR bit 32 out of 0..31
// rcc rejects this asm block: a CR bit past 31.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        crand 32,0,0
        nop
    Pdone:
    }
#endif
    return 0;
}
