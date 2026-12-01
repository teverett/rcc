// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rst': 9 isn't a restart vector (0-7, or address 0/8/16/.../56)
// rcc rejects this asm block: RST takes 0-7.
int main() {
#if defined(__8080__)
    asm {
        nop
        rst 8+1
        nop
    }
#endif
    return 0;
}
