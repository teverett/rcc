// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: needs an even register
// rcc rejects this asm block: DIV's dividend is the register pair R,R+1, so R must be even.
int main() {
#if defined(__PDP11__)
    asm {
        div r1,r3
    }
#endif
    return 0;
}
