// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'ldb'
// rcc rejects this asm block: a signed byte load, which does not exist (BWX loads zero-extend).
int main() {
#if defined(__alpha__)
    asm {
        nop
        ldb t0,0(t1)
        nop
    }
#endif
    return 0;
}
