// EXPECT: 7
// 'void*' is also usable as a struct member's own type, assigned through
// '.'/'->' the same as any other pointer member.
struct box {
    void *data;
    int tag;
};

int main() {
    struct box b;
    int x;
    int *ip;
    void *vp;

    x = 7;
    b.data = &x;
    b.tag = 1;

    vp = b.data;
    ip = (int *)vp;
    return *ip;
}
