// EXPECT_ERROR: takes 1 operand, not 2
// EXPECT_ERROR_TEXT: nop 1,2
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        nop 1,2
    }
    return 0;
}
