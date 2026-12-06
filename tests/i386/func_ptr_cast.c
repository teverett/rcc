// EXPECT: 5
// Regression: a cast to a function-pointer type didn't parse at all - `(void (*)(void))addr`
// failed both as a standalone cast and as a local's initializer (`void (*entry)(void) = (void
// (*)(void))addr;`). grammar/c/CParser.g4's castExpr alternative could only name a typeSpec,
// which has no function-pointer-declarator form; the only grammar rule for a function-pointer
// type at all was structMember's own named declarator ('(' '*' IDENT ')'), which requires a
// declared name between the parens and so couldn't appear anonymously inside a cast's own
// type-name. Added a funcPtrCastExpr alternative ('(' returnTypeSpec '(' '*' ')' '(' ... ')'
// ')' condExpr) reusing BuildAst.cpp's existing buildFuncPtrType() (already used for a
// function-pointer local/param/struct-member declarator) to build the cast's own type.
int add(int a, int b) {
    return a + b;
}

int call_through_cast(unsigned int addr, int x, int y) {
    int (*entry)(int, int) = (int (*)(int, int))addr;
    return (entry)(x, y);
}

int main() {
    return call_through_cast((unsigned int)add, 2, 3);
}
