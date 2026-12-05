// EXPECT: 5
//
// Regression test for the "a global touched only from an asm {} block gets
// dropped as dead code" bug: `scratch` never appears in any C expression at
// all - it's read and written only inside the asm block below - so
// UnusedGlobalElimination used to see it as completely unreferenced and
// remove its storage entirely, leaving the asm block's own `g_scratch`
// label undefined (an assembler error, not merely a wrong answer). Both
// UnusedGlobalElimination and DeadCodeElimination now scan an asm {}
// block's raw text for any global/local's own name before deciding it's
// dead (see UnusedGlobalElimination.cpp's own markAsmReferencedGlobals).
int scratch;
int result;

int main() {
    asm {
        ldai 5
        sta g_scratch
        lda g_scratch
        sta g_result
    }
    return result;
}
