// EXPECT: 1
//
// `x %= y` with an `unsigned int` y takes the unsigned remainder; a signed y keeps C's
// truncating signed remainder.
int g = -7;

int main() {
    int i = -7;
    i %= 4u;
    if (i != 1) return 0;
    g %= 10u;
    if (g != 9) return 0;
    int k = -7;
    k %= 4;
    if (k != -3) return 0;
    return 1;
}
