// EXPECT: 55
// if/else, while, for-via-while, switch, break, continue, and a far branch (a loop body long
// enough that safeBranch()'s short-branch-plus-JMP fallback is exercised, not just the common
// in-range case).
int main() {
    int i;
    int sum = 0;
    int n = 10;
    int big_sum = 0;

    i = 1;
    while (i <= n) {
        if (i % 2 == 0) {
            sum = sum + i;
        } else {
            sum = sum + i;
        }
        i = i + 1;
    }
    if (sum != 55) return 0;

    for (i = 0; i < 20; i = i + 1) {
        if (i % 3 == 0) continue;
        if (i > 15) break;
        switch (i % 4) {
            case 0: big_sum = big_sum + 1; break;
            case 1: big_sum = big_sum + 2; break;
            case 2: big_sum = big_sum + 3; break;
            default: big_sum = big_sum + 4; break;
        }
    }
    if (big_sum != 25) return 0;

    // A loop body padded with enough instructions to force a far (>127 byte) conditional
    // branch, verifying safeBranch()'s unconditional-JMP fallback actually gets used and still
    // reaches the right place.
    {
        int acc = 0;
        int j;
        for (j = 0; j < 3; j = j + 1) {
            if (j == 1) {
                acc = acc + 1; acc = acc + 1; acc = acc + 1; acc = acc + 1;
                acc = acc + 1; acc = acc + 1; acc = acc + 1; acc = acc + 1;
                acc = acc + 1; acc = acc + 1; acc = acc + 1; acc = acc + 1;
                acc = acc + 1; acc = acc + 1; acc = acc + 1; acc = acc + 1;
                acc = acc + 1; acc = acc + 1; acc = acc + 1; acc = acc + 1;
                acc = acc + 1; acc = acc + 1; acc = acc + 1; acc = acc + 1;
                acc = acc + 1; acc = acc + 1; acc = acc + 1; acc = acc + 1;
                acc = acc + 1; acc = acc + 1; acc = acc + 1; acc = acc + 1;
            } else {
                acc = acc + 100;
            }
        }
        if (acc != 232) return 0;
    }

    return 55;
}
