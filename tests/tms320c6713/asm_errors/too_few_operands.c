// EXPECT_ERROR: doesn't take 2 operands
// EXPECT_ERROR_TEXT: add .L2 b4,b5
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        add .L2 b4,b5
    }
    return 0;
}
