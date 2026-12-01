// EXPECT_ERROR: 'nop' can't be predicated
// EXPECT_ERROR_TEXT: [b0] nop 2
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        [b0] nop 2
    }
    return 0;
}
