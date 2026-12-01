// EXPECT_ERROR: unknown instruction 'bz'
// EXPECT_ERROR_TEXT: bz somewhere
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        bz somewhere
    }
    return 0;
}
