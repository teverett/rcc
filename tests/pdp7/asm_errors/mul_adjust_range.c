// A step count adjusted below 0.
// EXPECT_ERROR: 'mul' step count -1 is out of range
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        mul -023
    }
#endif
    return 0;
}
