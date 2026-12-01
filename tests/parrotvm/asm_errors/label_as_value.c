// EXPECT_ERROR: 'nowhere' is not a register or constant, and operand 2 of Parrot op 'set' is not a label
// EXPECT_ERROR_LINE: 5
// A bare name is a label, which set's value operand cannot be.
int main() {
    asm { set $I0, nowhere }
    return 0;
}
