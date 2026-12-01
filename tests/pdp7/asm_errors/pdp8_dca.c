// PDP-8 dca.
// EXPECT_ERROR: unknown instruction 'dca'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        dca 0100
    }
#endif
    return 0;
}
