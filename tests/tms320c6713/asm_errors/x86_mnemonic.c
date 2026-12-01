// EXPECT_ERROR: unknown instruction 'mov'
// EXPECT_ERROR_TEXT: mov eax,ebx
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        mov eax,ebx
    }
    return 0;
}
