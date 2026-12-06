// EXPECT: 11
// Regression: a cast used to bind tighter than a chained '->'/'.' member access or call.
// grammar/c/CParser.g4's condExpr rule listed castExpr before memberAccessPtrExpr/
// memberCallPtrExpr, so ANTLR4's precedence-climbing rewrite gave the cast the tighter
// binding: (short)dn->ops->write(1) parsed as ((short)dn)->ops->write(1) - the cast applying
// to dn alone, not the whole call's result - and failed with "'->' requires a pointer to a
// struct or union" (the cast's own result type, short, isn't one). Real C's own precedence has
// postfix '->'/'.'/call bind tighter than a prefix cast, so castExpr was moved to sit after
// those alternatives instead.
struct ops {
    int (*write)(int);
};
struct dev {
    struct ops *ops;
};

int do_write(int x) {
    return x + 1;
}

int main() {
    struct ops o;
    struct dev d;
    o.write = do_write;
    d.ops = &o;
    return (short)d.ops->write(10);
}
