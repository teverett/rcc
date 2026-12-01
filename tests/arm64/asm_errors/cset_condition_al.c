// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'cset' can't take condition 'al' in 'cset w0, al'
// rcc rejects this asm block: cset can't use al or nv.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        cset w0, al
        nop
main_done:
    }
#endif
    return 0;
}
