// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'jsr'
// rcc rejects this asm block: JSR PC,dst is the PDP-11's call; the VAX uses JSB, BSBB/BSBW or CALLS/CALLG.
int main() {
#if defined(__VAX__)
    asm {
        jsr pc,sub
        sub: rsb
    }
#endif
    return 0;
}
