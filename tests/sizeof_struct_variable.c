// EXPECT: 1
// sizeof(expr) on a bare struct/union read - a plain variable, an array
// element, a pointer dereference, or a member access - measures the
// operand's type without actually reading it, so it's never rejected the
// way a real (non-sizeof) read of the same expression would be (see
// IRBuilder.cpp's own measureExprType(), used only by ExprKind::Sizeof).
struct point {
    int x;
    int y;
};

union pun {
    int i;
    char c;
};

struct outer {
    struct point p;
};

int main() {
    struct point pt;
    union pun u;
    struct point arr[2];
    struct point *ptr = &pt;
    struct outer o;

    if (sizeof(pt) != sizeof(struct point)) return 0;
    if (sizeof(u) != sizeof(union pun)) return 0;
    if (sizeof(arr[0]) != sizeof(struct point)) return 0;
    if (sizeof(*ptr) != sizeof(struct point)) return 0;
    if (sizeof(o.p) != sizeof(struct point)) return 0;

    return 1;
}
