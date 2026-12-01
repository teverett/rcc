// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: no comma-separated operands
// rcc rejects this asm block: PDP-11 two-operand syntax isn't PDP-1 syntax.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        mov r0, r1
        hlt
    }
#endif
    return 0;
}
