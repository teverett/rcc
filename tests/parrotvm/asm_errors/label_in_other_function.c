// EXPECT_ERROR: label 'there' is not defined in an asm { } block of function 'main'
// EXPECT_ERROR_LINE: 10
// Labels are local to one function (one Parrot sub).
int helper() {
    asm { there: noop }
    return 0;
}
int main() {
    helper();
    asm { branch there }
    return 0;
}
