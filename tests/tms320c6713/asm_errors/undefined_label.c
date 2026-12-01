// EXPECT_ERROR: undefined symbol 'nowhere'
// EXPECT_ERROR_TEXT: b .S2 nowhere
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        b .S2 nowhere
    }
    return 0;
}
