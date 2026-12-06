// EXPECT: 7
// A real miscompile this exact shape caused (kunix's own userland/init/init.c split_cmd():
// https://github.com/teverett/kunix) - two SIBLING while loops (not one nested inside the
// other, unlike local_cse_nested_while_invalidation.c's own shape) sharing the same array-index
// subexpression `a[i]`, where the first loop's own body is a single statement with NO braces.
// cseVisit()'s own old comment said a brace-less If/While body was simply "left untouched" -
// meaning the first loop's own `i = i + 1;` write was never seen by this pass at all, so the
// `a[i]` candidate its own condition registered was never invalidated. The second loop's own
// condition (same `a[i]`, same slot) then matched that still-available, already-stale candidate
// and got permanently rewritten to read a temp that only the FIRST loop's own condition ever
// recomputes - so once the first loop exits, the second loop's own condition is really checking
// a fixed value forever, turning a real, short loop into an infinite one.
//
// `a` holds 2 zero bytes then a run of 5 ones (any nonzero works) then a terminating zero: the
// first loop (brace-less body) skips the two leading zeros, the second loop (braced body) sums
// every nonzero byte after that until the real zero terminator. A correct compile returns 5;
// the miscompile's own real symptom (confirmed against a live kunix boot - "ls dev" hanging
// forever rather than printing anything) is that the second loop's own condition gets stuck
// reading a fixed, never-again-recomputed value and never halts at all.
int f(void) {
    unsigned char a[16];
    unsigned char i;
    int sum;

    a[0] = 0;
    a[1] = 0;
    a[2] = 1;
    a[3] = 1;
    a[4] = 1;
    a[5] = 1;
    a[6] = 1;
    a[7] = 0;

    i = 0;
    while (a[i] == 0)
        i = i + 1;

    sum = 0;
    while (a[i]) {
        sum = sum + a[i];
        i = i + 1;
    }
    return sum;
}

int main() {
    return f() + 2;
}
