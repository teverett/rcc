// EXPECT: 42
// `o.fn()`/`p->fn()` (no arguments) - the grammar fix alone, independent
// of TypeWidths::supportsCallPtrArgs (this is the same 0-argument form
// every backend's own CallPtr already supported) - so unlike
// func_ptr_member_call.c (which needs real arguments, and so only
// lives under tests/i386/ and tests/6502/ for now), this one works on
// every target.
struct ops {
    int (*f)(void);
};

int g() { return 42; }

int main() {
    struct ops o;
    struct ops *p = &o;

    o.f = &g;
    if (o.f() != 42) return 0;
    return p->f();
}
