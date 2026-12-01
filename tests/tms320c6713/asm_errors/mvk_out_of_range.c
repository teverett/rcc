// EXPECT_ERROR: out of MVK's signed 16-bit range
// EXPECT_ERROR_TEXT: mvk .S2 40000,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        mvk .S2 40000,b3
    }
    return 0;
}
