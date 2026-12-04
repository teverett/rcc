// EXPECT: 1
//
// A character literal's octal escape (\ooo, 1-3 octal digits) and hex escape (\xhh..., one or
// more hex digits - see grammar/c/CLexer.g4's own CHARLIT_ESC) decode to that byte value, same
// spelling as ISO C's, same as STRINGLIT_ESC's. \101 and \x41 are both 'A' (65); an
// overflowing value truncates to its low 8 bits, so '\x141' is 0x41 ('A'), not an error.
int main() {
    int ok = 0;
    if ('\101' == 'A') ok += 1;
    if ('\x41' == 'A') ok += 2;
    if ('\x141' == 'A') ok += 4;
    return ok == 7;
}
