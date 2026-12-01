// EXPECT_ERROR: memory offset 32768 is out of range (0..32767)
// EXPECT_ERROR_TEXT: ldw .D2 *+b15[32768],b3
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        ldw .D2 *+b15[32768],b3
    }
    return 0;
}
