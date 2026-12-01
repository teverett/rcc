// EXPECT_ERROR: memory offset 32 is out of range
// EXPECT_ERROR_TEXT: ldw .D2 *+b4[32],b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        ldw .D2 *+b4[32],b3
    }
    return 0;
}
