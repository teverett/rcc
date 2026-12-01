// EXPECT: 1
// (a / b) * b + a % b == a for every sign combination, with % taking the dividend's sign (Parrot's
// own mod op takes the divisor's sign).
int id(int v) { return v; }

int check(int a, int b) { return (a / b) * b + a % b == a; }

int main() {
    if (!check(id(-7), 2) || !check(7, id(-2)) || !check(-7, -2) || !check(7, 2)) return 0;
    if (!check(id(-1), 3) || !check(id(-100), 7)) return 0;
    if (id(-7) % 2 != -1) return 0;
    if (id(7) % -2 != 1) return 0;
    if (id(-6) / 3 != -2) return 0;
    return 1;
}
