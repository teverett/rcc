// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'csel' operand 4 must be a condition (eq, ne, cs/hs, cc/lo, mi, pl, vs, vc, hi, ls, ge, lt, gt, le, al or nv), not 'xx' in 'csel x0, x1, x2, xx'
// rcc rejects this asm block: xx isn't a condition code.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        csel x0, x1, x2, xx
        nop
main_done:
    }
#endif
    return 0;
}
