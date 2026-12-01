// EXPECT_ERROR: must be an odd:even pair
// EXPECT_ERROR_TEXT: add .L2 b4,b5,b0:b1
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        add .L2 b4,b5,b0:b1
    }
    return 0;
}
