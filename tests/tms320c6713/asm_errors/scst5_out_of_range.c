// EXPECT_ERROR: constant 16 is out of range (-16..15)
// EXPECT_ERROR_TEXT: add .L2 16,b4,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        add .L2 16,b4,b3
    }
    return 0;
}
