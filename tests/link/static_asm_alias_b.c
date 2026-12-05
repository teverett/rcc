// Same-named 'static' as static_asm_alias_a.c's own `ctx`, in a
// completely independent object - plain C only, no asm{} block at all, so
// no alias ever gets emitted for this one (see emitStaticPlainAlias()'s
// own asm-text-scan gate). Confirms the two objects' same-named statics
// stay independent and never collide at link time.
static int ctx;

int otherCtx() {
    ctx = 0;
    return ctx;
}
