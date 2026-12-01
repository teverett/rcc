// EXPECT_ERROR: only one source per instruction can use the cross path
// EXPECT_ERROR_TEXT: add .L2X a4,a5,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        add .L2X a4,a5,b3
    }
    return 0;
}
