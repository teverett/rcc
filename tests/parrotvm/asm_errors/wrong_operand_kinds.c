// EXPECT_ERROR: no variant of Parrot op 'add' takes (int register, string register, int constant)
// EXPECT_ERROR_LINE: 5
// add has no variant mixing an integer and a string register.
int main() {
    asm { add $I0, $S1, 2 }
    return 0;
}
