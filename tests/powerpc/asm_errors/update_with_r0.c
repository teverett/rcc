// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: with rA = r0 is an invalid form
// rcc rejects this asm block: an update load with rA = r0.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        lwzu r3,8(r0)
        nop
    Pdone:
    }
#endif
    return 0;
}
