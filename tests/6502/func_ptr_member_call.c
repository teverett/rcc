// EXPECT: 10
// Calling a function-pointer struct member directly - `o.fn(args)` /
// `p->fn(args)` - rather than needing the extra parens a plain computed
// callee still requires (`(o.fn)(args)`, tests/func_ptr_call_with_args.c's
// own form). Lowers to the exact same ExprKind::CallPtr either way (see
// grammar/c/CParser.g4's own memberCallExpr/memberCallPtrExpr comment),
// so it's subject to the same TypeWidths::supportsCallPtrArgs gate -
// and, chained through a pointer-to-struct-of-pointer-to-struct
// (`dn->ops->write(...)`), the same "syscall dispatch table" idiom an
// OS kernel's own device/process tables use.
struct ops {
    int (*write)(int, int);
    int (*read)(int, int);
};

struct dev {
    struct ops *ops;
};

int doWrite(int buf, int len) { return buf + len; }
int doRead(int buf, int len) { return buf - len; }

int main() {
    struct ops o;
    struct dev d;
    struct dev *dn;

    o.write = &doWrite;
    o.read = &doRead;
    d.ops = &o;
    dn = &d;

    return dn->ops->write(3, 4) + o.write(1, 2);  // (3+4) + (1+2) = 10
}
