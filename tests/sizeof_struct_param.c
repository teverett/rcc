// EXPECT: 1
// Same fix as sizeof_struct_variable.c, exercised through a function
// parameter (a pointer, since a struct still can't be passed by value)
// and a global, not just a local.
struct point {
    int x;
    int y;
};

struct point g_pt;

int checkSize(struct point *p) {
    return sizeof(*p) == sizeof(struct point);
}

int main() {
    if (sizeof(g_pt) != sizeof(struct point)) return 0;
    if (!checkSize(&g_pt)) return 0;
    return 1;
}
