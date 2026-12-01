// PDP-1 jda.
// EXPECT_ERROR: unknown instruction 'jda'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        jda 0100
    }
#endif
    return 0;
}
