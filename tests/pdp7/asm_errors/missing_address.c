// A memory reference without its address.
// EXPECT_ERROR: 'lac' needs an address operand
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lac
    }
#endif
    return 0;
}
