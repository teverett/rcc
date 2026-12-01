// `x /= y` and `x %= y` divide in the operands' common type: signed for int and for chars (which
// promote to int), unsigned only when an operand is unsigned int.
// EXPECT: 31
int main() {
    int ok = 0;
    int x = -6;
    int y = -7;
    unsigned u = 65530u;
    signed char c = -100;
    unsigned char uc = 200;
    int i = -6;
    x /= 2;
    y %= 2;
    u /= 2;
    c /= 7;
    uc /= 3;
    i /= 2u;
    if (x == -3) ok += 1;
    if (y == -1) ok += 2;
    if (u == 32765u) ok += 4;
    if (c == -14 && uc == 66) ok += 8;
    if (i == 32765) ok += 16;
    return ok;
}
