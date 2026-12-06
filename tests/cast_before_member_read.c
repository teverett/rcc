// EXPECT: 7
// Second regression caused by the same root cause as cast_before_chained_member_call.c: a cast
// binding tighter than a chained member access, not just a member call. (int *)b.data used to
// parse as ((int *)b).data - casting the whole struct b to int* first, then trying '.' on that
// non-struct cast result - and failed with "'.' requires an addressable struct value", even
// though reading b.data with no cast around it, or assigning it to a local before casting that,
// both compiled fine. Fixed by the same castExpr-after-memberAccess grammar reordering.
struct box {
    void *data;
    int tag;
};

int main() {
    struct box b;
    int x;
    int *ip;

    x = 7;
    b.data = &x;
    b.tag = 1;

    ip = (int *)b.data;
    return *ip;
}
