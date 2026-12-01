// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: mismatched input '!' expecting NEWLINE
// rcc rejects this asm block: a '!' comment, which this grammar spells ';'.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ld [%o1],%o0 ! load
    }
#endif
    return 0;
}
