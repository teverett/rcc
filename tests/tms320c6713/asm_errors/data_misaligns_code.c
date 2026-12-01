// EXPECT_ERROR: data here leaves the next instruction off a 4-byte boundary
// EXPECT_ERROR_TEXT: db 1,2,3
// EXPECT_ERROR_LINE: 8
//
// Three data bytes at the end of an asm block leave the C code after it misaligned.
int main() {
    asm {
        db 1,2,3
    }
    return 0;
}
