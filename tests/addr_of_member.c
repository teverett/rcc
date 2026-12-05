// EXPECT: 1
// `&base->name`/`&base.name` (any depth of chaining) - the fix for a
// grammar-precedence bug: '.'/'->' are postfix operators in real C,
// binding tighter than prefix '&'/'*', so `&from->ctx` must parse as
// `&(from->ctx)`, not `(&from)->ctx` (which doesn't even type-check -
// `&from` is a pointer-to-pointer, not itself a pointer to a struct).
// See IRBuilder.cpp's own Unary "&" case (its MemberAccess branch) and
// grammar/c/CParser.g4's own comment on why memberAccessExpr/
// memberAccessPtrExpr now sit before derefExpr/addrOfExpr.
struct ctx {
    int a;
    int b;
};

struct proc {
    struct ctx ctx;
};

int main() {
    struct proc p;
    struct proc *from;
    struct ctx *pc;
    int *pa;

    from = &p;

    pc = &from->ctx;
    pc->a = 1;
    if (p.ctx.a != 1) return 0;

    pa = &from->ctx.b;
    *pa = 2;
    if (p.ctx.b != 2) return 0;

    return 1;
}
