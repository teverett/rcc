// EXPECT: 35
// A real function-pointer declarator (`int (*fp)(int);`), as a local and
// as a parameter - previously a parse error everywhere (see
// grammar/c/CParser.g4's own funcPtrParamTypeList/structMember comments).
// Its declared type collapses to the same plain, untyped pointer value a
// computed function address already was via a bare `int fp;` (see
// tests/func_ptr_call.c) - only a 0-argument `(expr)()` call is
// supported either way, so the parameter list here is accepted and
// checked but not itself enforced at a call site.
int f() { return 42; }
int g() { return 7; }

int callThrough(int (*cb)(void)) {
    return (cb)();
}

int main() {
    int (*fp)(void) = &f;
    int result;

    result = (fp)();        // through a local declared with the new syntax
    result = result - callThrough(&g);  // through a func-pointer parameter

    return result;  // 42 - 7 = 35
}
