// EXPECT: 7
// Assigning to a char/short parameter writes the same last bytes of its argument word that a
// read uses, so a modified narrow parameter reads back as the new value.
int bump(char c, short s) {
    c = c + 1;
    s = s - 2;
    c++;
    return c * 100000 + s;
}
int widen(unsigned char u) {
    u += 10;
    return u;
}

int main() {
    int ok = 0;
    if (bump(5, 300) == 7 * 100000 + 298) ok += 1;
    if (bump(-10, -1) == -8 * 100000 - 3) ok += 2;
    if (widen(250) == 4) ok += 4;
    return ok;
}
