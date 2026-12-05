// EXPECT: 1
//
// 'const' before a function's own return type (e.g. a getter like
// `static const char * state_name(...)`) is accepted the same way
// 'register' on a param is - see grammar/c/CParser.g4's functionDecl
// comment. It's unenforced (Type has no qualifier concept), purely a
// parse-level accommodation.
static const char *state_name(int x) {
    if (x == 0) return "zero";
    return "other";
}

const int answer(void) {
    return 42;
}

int main() {
    const char *s = state_name(0);
    if (s[0] != 'z') return 0;
    if (answer() != 42) return 0;
    return 1;
}
