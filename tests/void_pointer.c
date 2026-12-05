// EXPECT: 1
// 'void*' is a usable type everywhere an ordinary pointer is - a local, a
// global, a parameter, a cast target, and a sizeof operand - as long as
// it's never dereferenced without first casting to a concrete pointer
// type (void_pointer_deref_rejected.c and void_pointer_arith_rejected.c
// cover that restriction). sizeof comparisons, not hardcoded widths, keep
// this test's expected result the same across every target's own pointer
// width (see tests/types_sizeof_pointer.c's own comment for why).
void *g_vp;

int identity(void *vp) {
    int *ip = (int *)vp;
    return *ip;
}

int main() {
    int x;
    void *vp;

    if (sizeof(void *) != sizeof(int *)) return 0;

    x = 41;
    vp = &x;
    g_vp = vp;
    if (sizeof(vp) != sizeof(g_vp)) return 0;

    return identity(g_vp) == 41;
}
