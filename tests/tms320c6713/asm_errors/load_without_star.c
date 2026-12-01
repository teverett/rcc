// EXPECT_ERROR: needs a '*' memory operand
// EXPECT_ERROR_TEXT: ldw b4,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        ldw b4,b3
    }
    return 0;
}
