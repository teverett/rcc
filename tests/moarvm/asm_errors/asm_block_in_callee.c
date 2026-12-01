// EXPECT_ERROR: 'asm {}' blocks are not supported
// EXPECT_ERROR_LINE: 5
// Same rejection from a function other than main.
int helper(int v) {
    asm { mov r0, r1 }
    return v;
}
int main() { return helper(3); }
