// EXPECT: 8
//
// Same bug as asm_only_global_survives.c, with an array global instead of a
// scalar: `table` never appears in any C expression, only inside the asm
// block, so it used to be eliminated as dead and `g_table`'s label would be
// undefined at assemble time.
int table[4];
int result;

int main() {
    asm {
        ldai 8
        sta g_table+2
        lda g_table+2
        sta g_result
    }
    return result;
}
