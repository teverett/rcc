// EXPECT: 7
// Calling through a computed function address with real arguments -
// `(expr)(args)`, not just the 0-argument `(expr)()` tests/func_ptr_call.c
// already covers. Every argument passes through with no conversion
// (there's no declared callee signature to convert against until the
// callee is known, which it isn't at compile time - same passthrough an
// unprototyped external call's own arguments already get), and only
// lowers to a real call on a backend whose own TypeWidths::
// supportsCallPtrArgs is true (see Type.h's own comment).
int add(int a, int b) { return a + b; }

int callThrough(int (*fp)(int, int), int x, int y) {
    return (fp)(x, y);
}

int main() {
    int (*fp)(int, int);
    fp = &add;

    return callThrough(fp, 3, 4);  // 7
}
