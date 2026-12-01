// EXPECT_ERROR: doesn't execute on a .L unit
// EXPECT_ERROR_TEXT: mpy .L2 b4,b5,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        mpy .L2 b4,b5,b3
    }
    return 0;
}
