// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'cll'
// rcc rejects this asm block: the PDP-1 has no link register, so no cll.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        cll
        hlt
    }
#endif
    return 0;
}
