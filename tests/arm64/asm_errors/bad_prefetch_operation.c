// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'foo' isn't a prefetch operation (pld|pli|pst, l1|l2|l3, keep|strm) in 'prfm foo, [x0]'
// rcc rejects this asm block: foo isn't a prefetch operation.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        prfm foo, [x0]
        nop
main_done:
    }
#endif
    return 0;
}
