// `long` comparisons, every operator, both signed and unsigned - exercising this backend's
// own `<=`/`>` reduction to `<`/`>=` once equality is ruled out (see Msp430xCodegen.cpp's own
// genWideCompare() comment: the MSP430's condition codes have no direct less-or-equal/
// greater-than test).
// EXPECT: 1

int eq(long a, long b) { return a == b; }
int ne(long a, long b) { return a != b; }
int lt(long a, long b) { return a < b; }
int le(long a, long b) { return a <= b; }
int gt(long a, long b) { return a > b; }
int ge(long a, long b) { return a >= b; }
int ult(unsigned long a, unsigned long b) { return a < b; }
int uge(unsigned long a, unsigned long b) { return a >= b; }

int main() {
    int ok = 1;
    ok &= eq(100000L, 100000L);
    ok &= !eq(100000L, 100001L);
    ok &= ne(100000L, 100001L);
    ok &= !ne(5L, 5L);
    ok &= lt(-1L, 1L);
    ok &= !lt(1L, -1L);
    ok &= le(5L, 5L);
    ok &= le(4L, 5L);
    ok &= !le(6L, 5L);
    ok &= gt(5L, -5L);
    ok &= !gt(-5L, 5L);
    ok &= ge(5L, 5L);
    ok &= ge(6L, 5L);
    ok &= !ge(4L, 5L);
    ok &= ult(1UL, 0xFFFFFFFFUL);       // unsigned: 1 < huge
    ok &= !uge(1UL, 0xFFFFFFFFUL);
    ok &= uge(0xFFFFFFFFUL, 1UL);
    return ok;
}
