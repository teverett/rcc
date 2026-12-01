// An EAE step count is 6 bits.
// EXPECT_ERROR: 'lrs' step count 0100 is out of range
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lrs 0100
    }
#endif
    return 0;
}
