// EXPECT: 1
// A union nested as a struct member, and a struct nested as a union
// member - both resolved the same recursive way a struct-in-struct
// already was (see IRBuilder.cpp's own resolveStructType(), now shared
// by both base types).
struct point {
    int x;
    int y;
};

union value {
    int asInt;
    struct point asPoint;
};

struct tagged {
    int tag;
    union value v;
};

int main() {
    struct tagged t;

    t.tag = 1;
    t.v.asInt = 42;
    if (t.v.asInt != 42) return 0;

    t.v.asPoint.x = 3;
    t.v.asPoint.y = 4;
    if (t.v.asPoint.x != 3) return 0;
    if (t.v.asPoint.y != 4) return 0;

    return 1;
}
