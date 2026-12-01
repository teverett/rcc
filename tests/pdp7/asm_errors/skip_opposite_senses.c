// sma (bit 8 clear) with szl (bit 8 set).
// EXPECT_ERROR: opposite senses
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        sma szl
    }
#endif
    return 0;
}
