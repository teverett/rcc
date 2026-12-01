// EXPECT_ERROR: is a C64x instruction; the TMS320C6713 is a C67x
// EXPECT_ERROR_TEXT: add4 b4,b5,b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        add4 b4,b5,b3
    }
    return 0;
}
