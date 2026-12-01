// EXPECT: 742
// An asm block adds into a C global with a load-acquire-exclusive/store-release-exclusive
// retry loop, then updates a second element with load-acquire/store-release around a barrier.
int counter[2];

int main() {
    counter[0] = 40;
    counter[1] = 0;
    asm {
        movz x2, g_counter
        movk x2, g_counter, lsl 16
    retry:
        ldaxr w0, [x2]
        add w0, w0, 2
        stlxr w1, w0, [x2]
        cbnz w1, retry
        dmb ish
        add x3, x2, 4
        ldar w4, [x3]
        add w4, w4, 7
        stlr w4, [x3]
        clrex
    }
    return counter[0] + counter[1] * 100;
}
