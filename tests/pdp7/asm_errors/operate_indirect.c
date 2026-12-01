// Bit 4 of an operate word selects law, so `i` is rejected.
// EXPECT_ERROR: 'cla' (operate group) has no indirect form
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        cla i
    }
#endif
    return 0;
}
