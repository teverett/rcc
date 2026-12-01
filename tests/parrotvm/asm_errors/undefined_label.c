// EXPECT_ERROR: label 'nowhere' is not defined in an asm { } block of function 'main'
// EXPECT_ERROR_LINE: 6
// A branch target must be a label defined by an asm block in the same function.
int main() {
    int x = 1;
    asm { branch nowhere }
    return x;
}
