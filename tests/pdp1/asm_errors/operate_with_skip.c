// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sza' (skip group) can't combine with 'cla' (operate group)
// rcc rejects this asm block: operate and skip microinstructions don't combine.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        cla sza
        hlt
    }
#endif
    return 0;
}
