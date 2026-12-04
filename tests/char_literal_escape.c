// EXPECT: 31
//
// A character literal's named escapes (\\ \' \n \t \r - see grammar/c/CLexer.g4's own
// CHARLIT_ESC) decode the same way STRINGLIT_ESC's do, just restricted to exactly one
// character between the quotes.
int main() {
    int ok = 0;
    if ('\n' == 10) ok += 1;
    if ('\t' == 9) ok += 2;
    if ('\r' == 13) ok += 4;
    if ('\\' == 92) ok += 8;
    if ('\'' == 39) ok += 16;
    return ok;
}
