// EXPECT: 21
//
// Same label-mangling bug as asm_static_global_plain_label.c, for a
// file-scope 'static' function instead of a variable: its real assembled
// label is "fn_" + sourceName (see M6502Codegen.h's own label()), which
// used to always carry mangleStaticName()'s file-qualified form for a
// 'static' function too. IRBuilder's finalizeStaticLabels() reverts it
// back to plain "fn_helper" here, since nothing else in this program needs
// the mangled form to stay unique.
static int helper() {
    return 21;
}

int result;

int main() {
    asm {
        jsr fn_helper
        lda ac
        sta g_result
    }
    return result;
}
