// EXPECT: 21
// Same label-mangling bug as static_asm_alias_a.c, for a file-scope
// 'static' function reached from asm{} under real separate compilation.
// Its real assembled label ("fn_" + sourceName) is link-unique-mangled;
// emitStaticPlainAlias() additionally binds the plain "fn_helper" spelling
// as an intra-file-only alias whenever this file's own asm{} text uses it.
// otherHelper_b.c's own same-named `helper` never touches asm, so the two
// objects' same-named statics stay independent.
static int helper() {
    return 21;
}

extern int otherHelper();

int result;

int main() {
    asm {
        jsr fn_helper
        lda ac
        sta g_result
    }
    return result + otherHelper();
}
