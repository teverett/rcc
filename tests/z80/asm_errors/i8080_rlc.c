// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: the 8080's accumulator-only 'rlc' is 'rlca' on the Z80
// rcc rejects this asm block: the 8080's RLC, which the Z80 calls RLCA.
int main() {
#if defined(__Z80__)
    asm {
        nop
        rlc
        nop
    }
#endif
    return 0;
}
