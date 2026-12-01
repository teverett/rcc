// halt stops the machine wherever it is reached; the result is register a at that point, so
// main's own return never runs.
// EXPECT_BYTES: 02 00 01 4D 00 00 00 00
// EXPECT: 77
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 77
        halt
    }
#endif
    return 1;
}
