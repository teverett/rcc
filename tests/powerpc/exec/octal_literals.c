// EXPECT: 63
// Octal literals in an initializer, a case label, an enum value and an array size.
enum Oct { E = 010 };
int g = 017;
int sized[010];
int after = 77;

int pick(int v) {
    switch (v) {
        case 012:
            return 1;
        case 12:
            return 2;
        default:
            return 0;
    }
}

int main() {
    int ok = 0;
    int lv = 0100;
    if (g == 15) ok += 1;
    if (lv == 64) ok += 2;
    if (E == 8) ok += 4;
    sized[7] = 9;
    if (sized[7] == 9 && after == 77 && (int)&after - (int)&sized[0] == 32) ok += 8;
    if (pick(10) == 1 && pick(12) == 2) ok += 16;
    if (00 == 0 && 0777 == 511) ok += 32;
    return ok;
}
