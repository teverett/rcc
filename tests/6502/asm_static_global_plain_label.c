// EXPECT: 11
//
// Regression test for the "a static global becomes unreachable from asm{}
// by its g_ name" bug: a file-scope 'static' variable used to always get
// link-unique-mangled into its own sourceName (mangleStaticName(), see
// IRBuilder.cpp), so its real assembled label was something like
// "g___rcc_local_<sanitized-file>_ctx" - unguessable from C source, even
// though the ordinary non-static convention is just "g_" + the C name.
// IRBuilder's own finalizeStaticLabels() now reverts a static's label back
// to its plain C name whenever nothing else in the program needs the
// mangled form to stay unique, so `g_ctx` is reachable here exactly like a
// non-static global would be.
static int ctx;

int main() {
    asm {
        ldai 11
        sta g_ctx
    }
    return ctx;
}
