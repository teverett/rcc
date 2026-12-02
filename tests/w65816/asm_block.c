// EXPECT: 17286
// XBA (exchange the accumulator's high/low bytes) has no C-level expression to trigger it, so
// it's only reachable through the `asm { }` escape hatch (see docs/language.md's "Inline asm") -
// manipulates `ac` directly, the same pseudo-register the compiler's own return-value
// convention already reads back (see W65816Codegen.h), so the result is checkable with no other
// instructions involved: loads $1122, swaps bytes to get $2211, adds $2175 to get $4386 (17286
// decimal - this file's "// EXPECT: N" is always decimal, per tests/run_tests.sh's own
// convention, even though the arithmetic here is easiest to follow in hex).
int main() {
    asm {
        ldai 0x1122
        sta ac
        lda ac
        xba
        sta ac
        clc
        lda ac
        adci 0x2175
        sta ac
    }
}
