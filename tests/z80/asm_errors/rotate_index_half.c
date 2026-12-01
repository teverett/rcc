// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rlc' has no form for an index-register half
// rcc rejects this asm block: a CB-group instruction on an index half.
int main() {
#if defined(__Z80__)
    asm {
        nop
        rlc ixh
        nop
    }
#endif
    return 0;
}
