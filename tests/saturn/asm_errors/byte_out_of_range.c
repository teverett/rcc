// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'db' value 256 is out of range (-128 to 255)
// EXPECT_ERROR_TEXT: in 'db 256'
// rcc rejects this asm block: db holds one byte.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        db 256
    }
#endif
    return 0;
}
