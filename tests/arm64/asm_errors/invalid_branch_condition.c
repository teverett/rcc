// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'b.zz' has an invalid condition 'zz' (eq, ne, cs/hs, cc/lo, mi, pl, vs, vc, hi, ls, ge, lt, gt, le, al or nv) in 'b.zz main_done'
// rcc rejects this asm block: b.zz isn't a conditional branch.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        b.zz main_done
        nop
main_done:
    }
#endif
    return 0;
}
