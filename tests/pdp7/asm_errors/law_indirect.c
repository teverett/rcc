// law has no indirect form.
// EXPECT_ERROR: 'law' (law) has no indirect form
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        law i 5
    }
#endif
    return 0;
}
