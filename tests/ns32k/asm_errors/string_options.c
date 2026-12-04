// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: string options are b (backward) and one of w (while match) or u (until match)
// rcc rejects this asm block: a string instruction takes only b, w and u.
int main() {
#if defined(__NS32K__)
    asm {
        movsb w, u
    }
#endif
    return 0;
}
