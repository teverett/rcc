// EXPECT_ERROR: unknown Parrot op 'add_i'
// EXPECT_ERROR_LINE: 6
// A MoarVM op (the sibling VM backend) is not a Parrot op.
int main() {
    int x = 1;
    asm { add_i $I0, $I1, $I2 }
    return x;
}
