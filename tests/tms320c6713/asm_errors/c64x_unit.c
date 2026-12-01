// EXPECT_ERROR: C64x data-path spelling
// EXPECT_ERROR_TEXT: ldw .D2T1 *b4,a3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        ldw .D2T1 *b4,a3
    }
    return 0;
}
