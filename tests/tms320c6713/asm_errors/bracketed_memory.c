// EXPECT_ERROR: bracketed operand isn't part of this target's dialect
// EXPECT_ERROR_TEXT: ldw .D2 [b4],b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        ldw .D2 [b4],b3
    }
    return 0;
}
