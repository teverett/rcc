// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: mask end 32 out of 0..31
// rcc rejects this asm block: an rlwinm mask bound past 31.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        rlwinm r3,r4,1,2,32
        nop
    Pdone:
    }
#endif
    return 0;
}
