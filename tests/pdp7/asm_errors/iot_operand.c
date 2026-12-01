// A named IOT takes no operand.
// EXPECT_ERROR: unexpected operand '5' for 'ion'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        ion 5
    }
#endif
    return 0;
}
