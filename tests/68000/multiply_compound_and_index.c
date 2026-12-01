// EXPECT: 7
// `*=` and a struct array's index scaling (a non-power-of-two element size, scaled by a real
// multiply) with 32-bit operands.
struct T {
    char a;
    char b;
    char c;
};

int main() {
    long v = 70000;
    int ok = 0;
    struct T arr[4];
    struct T *p;
    int i = 3;
    v *= 70000;
    if (v == 605032704) ok += 1;
    v = -5;
    v *= 100000;
    if (v == -500000) ok += 2;
    p = &arr[0];
    arr[i].c = 9;
    if ((char *)&arr[i] - (char *)p == 9 && arr[3].c == 9) ok += 4;
    return ok;
}
