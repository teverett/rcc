// EXPECT_ERROR: executes only on .S2
// EXPECT_ERROR_TEXT: mvc .S1 a4,amr
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        mvc .S1 a4,amr
    }
    return 0;
}
