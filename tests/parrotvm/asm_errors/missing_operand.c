// EXPECT_ERROR: Parrot op 'exit' takes 1 operand, not 0
// EXPECT_ERROR_LINE: 5
// exit needs its status operand.
int main() {
    asm { exit }
    return 0;
}
