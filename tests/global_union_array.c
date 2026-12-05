// EXPECT: 1
// Same fix as global_struct_array.c, for a global array of union
// instead of struct. Byte order (which member byte ends up where) is
// target-endianness-dependent and deliberately not asserted here - see
// tests/union_type_pun.c's own comment - only that each array element's
// own members overlap (a struct-like, non-overlapping bug would leave
// element 1 at 0).
union pun {
    int i;
    char bytes[4];
};

union pun arr[2];

int main() {
    int sum;

    arr[1].i = 0;
    arr[1].bytes[0] = 1;
    arr[1].bytes[1] = 2;
    arr[1].bytes[2] = 3;
    arr[1].bytes[3] = 4;

    if (arr[1].i == 0) return 0;

    sum = arr[1].bytes[0] + arr[1].bytes[1] + arr[1].bytes[2] + arr[1].bytes[3];
    if (sum != 10) return 0;

    return 1;
}
