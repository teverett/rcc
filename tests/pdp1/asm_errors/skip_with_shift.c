// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ral' (shift group) can't combine with 'sza' (skip group)
// rcc rejects this asm block: skip and shift instructions don't combine.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        sza ral 1
        hlt
    }
#endif
    return 0;
}
