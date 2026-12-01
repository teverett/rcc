// EXPECT_ERROR: Parrot op 'add' takes 2 or 3 operands, not 4
// EXPECT_ERROR_LINE: 5
// add takes two or three operands.
int main() {
    asm { add $I0, $I1, $I2, $I3 }
    return 0;
}
