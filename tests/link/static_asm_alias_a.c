// EXPECT: 11
// Regression test for the "a static global becomes unreachable from asm{}
// by its g_ name" bug under real separate compilation (--format=coff,
// then --link): `ctx`'s real assembled label is link-unique-mangled
// (IRBuilder.cpp's own mangleStaticName()), since under separate
// compilation there's no way to know whether some other, independently
// compiled object also declares a same-named 'static'. A target's own
// codegen now additionally binds the plain "g_ctx" spelling as an
// intra-file-only alias equate (never promoted to this object's own
// linkable symbol table) whenever an asm{} block in this same file
// actually uses it - see M6502Codegen.cpp's own emitStaticPlainAlias().
// static_asm_alias_b.c's own same-named `ctx` never touches asm at all,
// confirming the alias doesn't collide with - or need to care about - an
// unrelated same-named 'static' in a different object. Only wired up for
// 6502/65c02 in run_link_tests.sh's own dispatch - every other target
// there never even compiles this file.
static int ctx;

extern int otherCtx();

int main() {
    asm {
        ldai 11
        sta g_ctx
    }
    return ctx + otherCtx();
}
