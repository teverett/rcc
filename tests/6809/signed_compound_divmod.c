// EXPECT: 6
// `/=` and `%=` on signed ints use signed division; on unsigned ints, unsigned division.
int main() {
    int a;
    int b;
    unsigned u;
    int result;
    result = 0;
    a = -7;
    a /= 2;
    if (a == -3) result = result + 1;
    b = -7;
    b %= 2;
    if (b == -1) result = result + 1;
    a = 7;
    a /= -2;
    if (a == -3) result = result + 1;
    u = 65529u;
    u /= 2;
    if (u == 32764u) result = result + 1;
    u = 65529u;
    u %= 10;
    if (u == 9) result = result + 1;
    b = 9;
    b %= -4;
    if (b == 1) result = result + 1;
    return result;
}
