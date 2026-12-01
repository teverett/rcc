// EXPECT: 1
// Octal (leading 0) and hex (0x) constants in local array initializers, static local
// initializers, enum values and array sizes (sized[010] holds eight elements) keep their C values.
enum Base { E_OCT = 010, E_HEX = 0x10 };

int counter(void) {
    static int n = 0x7;
    n = n + 1;
    return n;
}

int main() {
    int la[3] = {010, 0x10, 0};
    int sized[010];
    int i;
    if (la[0] != 8) return 0;
    if (la[1] != 16) return 0;
    if (E_OCT != 8) return 0;
    if (E_HEX != 16) return 0;
    if (counter() != 8) return 0;
    if (counter() != 9) return 0;
    for (i = 0; i < 8; i++) sized[i] = i;
    if (sized[7] + sized[0] != 7) return 0;
    return 1;
}
