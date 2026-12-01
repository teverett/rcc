// EXPECT_ERROR: PIR directives are not accepted in asm { }
// EXPECT_ERROR_LINE: 5
// Only op instructions and labels are accepted, not PIR directives.
int main() {
    asm { .local int x }
    return 0;
}
