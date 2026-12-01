// EXPECT_ERROR: unknown instruction 'frob'
// EXPECT_ERROR_TEXT: frob b4,b5,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        frob b4,b5,b3
    }
    return 0;
}
