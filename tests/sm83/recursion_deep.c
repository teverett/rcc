// EXPECT: 120
// Deep-ish recursion stresses this backend's software frame pointer: every call saves the
// caller's `fp` on the real stack and restores it on return (see SM83Codegen.h's own header
// comment on why SM83 needs one at all, unlike Z80's `ix`). A bug there would show up as a
// wrong result or a corrupted stack long before this unwinds.
int fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}

int sum_to(int n) {
    if (n == 0) return 0;
    return n + sum_to(n - 1);
}

int main() {
    int a;
    int b;
    a = fact(5);
    b = sum_to(10);
    return a == 120 && b == 55 ? a : 0;
}
