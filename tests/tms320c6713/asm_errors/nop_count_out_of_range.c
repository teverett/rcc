// EXPECT_ERROR: NOP cycle count 10 is out of range (1..9)
// EXPECT_ERROR_TEXT: nop 10
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        nop 10
    }
    return 0;
}
