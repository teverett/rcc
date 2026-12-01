// mul's built-in step count changes only with +N or -N.
// EXPECT_ERROR: change it with +N or -N
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        mul 5
    }
#endif
    return 0;
}
