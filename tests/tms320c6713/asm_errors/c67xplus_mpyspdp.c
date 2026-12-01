// EXPECT_ERROR: is a C67x+ instruction
// EXPECT_ERROR_TEXT: mpyspdp .M2 b4,b7:b6,b9:b8
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        mpyspdp .M2 b4,b7:b6,b9:b8
    }
    return 0;
}
