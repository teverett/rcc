// EXPECT: 1
//
// Globals, statics and initializers in absolute mode, Locals and Params in frame memory mode,
// computed addresses through 0(r2): arrays of every element width, pointers, pointer-to-global
// initializers, structs (global, local and a local array of them), and long long arrays.
struct point {
    int x;
    short y;
    char tag;
};

char bytes[5] = {1, 2, 3, 4, 5};
short halves[3] = {-1, 300, -300};
int words[4] = {10, 20, 30, 40};
long long wides[2] = {5000000000, -1};
int last_word = 40;
int *ptr_table[2] = {words, last_word};
struct point gp;

int counter() {
    static int calls = 0;
    calls = calls + 1;
    return calls;
}

int sum_bytes(char *p, int n) {
    int s;
    int i;
    s = 0;
    for (i = 0; i < n; i++) s = s + p[i];
    return s;
}

int main() {
    int loc[6] = {6, 5, 4, 3, 2, 1};
    long long lw[2];
    struct point p;
    struct point pts[3];
    int *q;
    int i;
    if (sum_bytes(&bytes, 5) != 15) return 0;
    if (halves[0] + halves[1] + halves[2] != -1) return 0;
    if (words[3] - words[0] != 30) return 0;
    if (wides[0] + wides[1] != 4999999999LL) return 0;
    if (*ptr_table[1] != 40 || *ptr_table[0] != 10) return 0;
    q = &words[1];
    *q = *q + 2;
    if (words[1] != 22) return 0;
    q = &loc;
    if (q[2] != 4 || q[5] != 1) return 0;
    for (i = 0; i < 6; i++) loc[i] = loc[i] * 10;
    if (loc[0] + loc[5] != 70) return 0;
    lw[0] = -7LL;
    lw[1] = 9000000000LL;
    if (lw[1] + lw[0] != 8999999993LL) return 0;
    p.x = 100000;
    p.y = -5;
    p.tag = 'A';
    if (p.x + p.y + p.tag != 100060) return 0;
    pts[0].x = 0;
    pts[2].x = 7;
    pts[2].y = 8;
    pts[1].tag = 9;
    if (pts[2].x + pts[2].y + pts[1].tag + pts[0].x != 24) return 0;
    gp.y = 300;
    gp.tag = -2;
    if (gp.x + gp.y + gp.tag != 298) return 0;
    counter();
    counter();
    if (counter() != 3) return 0;
    bytes[4] = 250;
    if (bytes[4] != -6) return 0;
    return 1;
}
