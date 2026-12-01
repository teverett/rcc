// EXPECT_ERROR: PIR assignment syntax is not accepted in asm { }
// EXPECT_ERROR_LINE: 5
// PIR's infix assignment form is not accepted; the op form (set $I0, 5) is.
int main() {
    asm { $I0 = 5 }
    return 0;
}
