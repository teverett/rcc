// EXPECT_EXIT: 3
// EXPECT_STDOUT: 12
// The exit op in an asm { } block ends the program with its status; print output before it
// is kept.
int main() {
#ifdef __PARROTVM__
    asm {
        set $I0, 12
        say $I0
        exit 3
    }
#endif
    return 9;
}
