// EXPECT: 1
//
// Branches over bodies large enough to need two- and four-byte displacements (the assembler
// settles each Bcond/BR's size across layout passes), nested loops with break and continue,
// switch, goto, and the short-circuit operators.
int x;

int classify(int v) {
    switch (v) {
        case 0: return 10;
        case 1: return 11;
        case 5: return 15;
        default: return -1;
    }
}

int main() {
    int i;
    int j;
    int total;
    x = 0;
    if (x == 0) {
        i = 0;
        while (i < 600) {  // each iteration's body is long enough to need a word displacement back
            x = x + i * 3 - i * 2 - i + 1;
            x = x + i * 3 - i * 2 - i + 1;
            x = x + i * 3 - i * 2 - i + 1;
            x = x + i * 3 - i * 2 - i + 1;
            x = x + i * 3 - i * 2 - i + 1;
            x = x + i * 3 - i * 2 - i + 1;
            x = x + i * 3 - i * 2 - i + 1;
            x = x + i * 3 - i * 2 - i + 1;
            x = x + i * 3 - i * 2 - i + 1;
            x = x + i * 3 - i * 2 - i + 1;
            i = i + 1;
        }
    }
    if (x != 6000) return 0;
    total = 0;
    for (i = 0; i < 10; i++) {
        if (i == 3) continue;
        for (j = 0; j < 10; j++) {
            if (j == 4) break;
            total = total + j;
        }
        if (i == 8) break;
    }
    if (total != 8 * 6) return 0;
    if (classify(0) != 10 || classify(5) != 15 || classify(3) != -1) return 0;
    i = 0;
again:
    i = i + 1;
    if (i < 5) goto again;
    if (i != 5) return 0;
    if (!(i == 5 && x == 6000) || (i == 4 || x == 1)) return 0;
    if (!0 != 1 || !7 != 0) return 0;
    return 1;
}
