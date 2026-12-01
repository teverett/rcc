// Two stepped EAE commands.
// EXPECT_ERROR: 'lls' can't combine with 'lrs'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lrs 1 lls 1
    }
#endif
    return 0;
}
