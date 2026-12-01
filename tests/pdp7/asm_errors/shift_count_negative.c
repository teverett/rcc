// A negative step count.
// EXPECT_ERROR: 'als' step count can't be negative
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        als -1
    }
#endif
    return 0;
}
