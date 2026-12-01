// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'shl count' value 32 is out of range (0 to 31)
// EXPECT_ERROR_TEXT: in 'shl a, 32'
// rcc rejects this asm block: a shift count is 0-31.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        shl a, 32
    }
#endif
    return 0;
}
