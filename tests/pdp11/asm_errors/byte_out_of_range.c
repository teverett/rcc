// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: is outside -128..255
// rcc rejects this asm block: A byte holds -128..255.
int main() {
#if defined(__PDP11__)
    asm {
        db 256
    }
#endif
    return 0;
}
