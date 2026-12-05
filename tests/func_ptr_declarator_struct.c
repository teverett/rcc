// EXPECT: 10
// A function-pointer declarator as a struct member (`int (*op)(void);`) -
// see func_ptr_declarator.c's own comment for what its declared type
// collapses to and why only a 0-argument call is supported (so, same as
// that test, the pointed-to function itself takes none either).
int ten() { return 10; }

struct handler {
    int (*op)(void);
    int tag;
};

int main() {
    struct handler h;

    h.op = &ten;
    h.tag = 1;

    return (h.op)();
}
