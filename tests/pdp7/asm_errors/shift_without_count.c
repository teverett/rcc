// An EAE shift needs a step count.
// EXPECT_ERROR: 'lrs' needs a step count 0-077
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lrs
    }
#endif
    return 0;
}
