// EXPECT_ERROR: predicate register A0 exists only on the C64x
// EXPECT_ERROR_TEXT: [a0] add .L2 b4,b5,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        [a0] add .L2 b4,b5,b3
    }
    return 0;
}
