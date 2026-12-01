// EXPECT_ERROR: must be written .L2X
// EXPECT_ERROR_TEXT: add .L2 b4,a5,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        add .L2 b4,a5,b3
    }
    return 0;
}
