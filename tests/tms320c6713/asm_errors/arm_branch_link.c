// EXPECT_ERROR: unknown instruction 'bl'
// EXPECT_ERROR_TEXT: bl somewhere
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        bl somewhere
    }
    return 0;
}
