// EXPECT_ERROR: operand 1 of Parrot op 'branch' must be a label, not '7'
// EXPECT_ERROR_LINE: 5
// A raw branch offset is not accepted; branch targets are labels.
int main() {
    asm { branch 7 }
    return 0;
}
