// EXPECT_ERROR: register 'b4' can't be used inside an expression
// EXPECT_ERROR_TEXT: mvk .S2 b4+1,b3
// EXPECT_ERROR_LINE: 9
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        nop
        mvk .S2 b4+1,b3
    }
    return 0;
}
