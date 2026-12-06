// EXPECT: 4
// Regression for a real i386 codegen bug: I386Codegen::genStmt()'s LocalDecl case stored a
// narrower-than-int local's own initializer with a bare 32-bit `mov [addr],eax` instead of a
// width-correct store. Harmless for the variable itself, but operandOf()/addr() can place a
// 2-byte local as little as 2 bytes below ebp (see ir::localLowOffset() in src/ir/IR.h), so the
// extra 2 bytes this wrote landed on the caller's saved ebp right above it - corrupting it for
// good the moment any later code (here, a struct-member dispatch call, the same
// "syscall dispatch table" idiom func_ptr_member_call.c already covers) relied on ebp again.
// mylen()'s own while loop is what actually exercises the buggy store (a 0-length/no-loop
// `short n = 0;` with nothing after it never reads n back, so dead-store elimination removes it
// before this ever mattered).
struct ops {
    int (*write)(char *, short);
};
struct dev {
    struct ops *ops;
};

short mylen(char *s) {
    short n = 0;
    while (s[n])
        n++;
    return n;
}

int doWrite(char *s, short len) {
    return len;
}

int main() {
    struct ops o;
    struct dev d;
    struct dev *dn;
    short n;

    o.write = &doWrite;
    d.ops = &o;
    dn = &d;

    n = mylen("hi");
    return dn->ops->write("hi", n) + n;  // doWrite returns len (2) + n (2) = 4
}
