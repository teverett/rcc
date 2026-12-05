// EXPECT: 5
//
// 'const' before the return type of a non-'static' function (the
// other functionDecl alternative - see grammar/c/CParser.g4) is
// accepted the same way the 'static' alternative is, including on a
// forward prototype declaration.
const int get_five(void);

const int get_five(void) {
    return 5;
}

int main() {
    return get_five();
}
