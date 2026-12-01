// EXPECT_ERROR: no form of 'add' takes these operand types
// EXPECT_ERROR_TEXT: add .L2 b4,b5,5
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        add .L2 b4,b5,5
    }
    return 0;
}
