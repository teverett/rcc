// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: has no indirect form
// rcc rejects this asm block: operate-group bit 5 is not defined.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        cma i
        hlt
    }
#endif
    return 0;
}
