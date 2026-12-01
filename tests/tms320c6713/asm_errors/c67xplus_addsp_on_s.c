// EXPECT_ERROR: is a C67x+ instruction
// EXPECT_ERROR_TEXT: addsp .S2 b4,b5,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        addsp .S2 b4,b5,b3
    }
    return 0;
}
