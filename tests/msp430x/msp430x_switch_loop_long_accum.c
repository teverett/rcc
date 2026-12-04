// `switch`/`break`/`continue` inside loops, accumulating into a `long`, plus a far (out of
// the +-511-word MSP430 jump range) branch forced by padding - exercising safeBranch()'s own
// short-branch-plus-BR fallback (see Msp430xCodegen.h's own class comment).
// EXPECT: 0

int classify(int n) {
    switch (n % 4) {
        case 0: return 0;
        case 1: return 1;
        case 2: return 2;
        default: return 3;
    }
}

long accumulate(int limit) {
    long total = 0;
    for (int i = 0; i < limit; i++) {
        if (i % 7 == 0) continue;
        int c = classify(i);
        if (c == 3) {
            total = total + 3;
        } else {
            total = total + c;
        }
        if (total > 1000000L) break;
    }
    return total;
}

// A deliberately large function body (many near-trivial statements) to push at least one of
// this test's own branches past the MSP430's +-511-word conditional-jump range, so the far
// unconditional `BR` safeBranch() falls back to actually has to be taken.
int filler(int x) {
    int acc = x;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1; acc += 1;
    if (x < 0) {
        acc -= 1000;
    }
    return acc;
}

int main() {
    long total = accumulate(20);  // i=1..19 skipping multiples of 7 (0,7,14): classify sums
    int f = filler(5);             // 5 + 80 = 85

    long expected = 0;
    for (int i = 1; i < 20; i++) {
        if (i % 7 == 0) continue;
        int c = classify(i);
        expected = expected + ((c == 3) ? 3 : c);
    }

    long result = (total - expected) + (f - 85);
    return (int)result;
}
