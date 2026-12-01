// EXPECT_ERROR: integer constant '9223372036854775808' does not fit Parrot's 64-bit INTVAL
// EXPECT_ERROR_LINE: 5
// An integer constant must fit a 64-bit INTVAL.
int main() {
    asm { set $I0, 9223372036854775808 }
    return 0;
}
