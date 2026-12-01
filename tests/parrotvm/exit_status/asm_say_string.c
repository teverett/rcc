// EXPECT_EXIT: 0
// EXPECT_STDOUT: hello, parrot
// say with a string constant from an asm { } block.
int main() {
#ifdef __PARROTVM__
    asm {
        print 'hello, '
        say "parrot"
    }
#endif
    return 0;
}
