// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rst': 9 isn't a restart vector (0-7, or address 0/8/16/.../56)
// rcc rejects this asm block: RST takes a vector 0-7 or its address 0/8/.../56.
int main() {
#if defined(__8008__)
    asm {
        hlt
        rst 9
        hlt
    }
#endif
    return 0;
}
