// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'foo'
// rcc rejects this asm block: foo isn't a PDP-1 instruction.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        foo 0100
        hlt
    }
#endif
    return 0;
}
