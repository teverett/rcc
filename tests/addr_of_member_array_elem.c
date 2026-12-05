// EXPECT: 42
// Same fix as addr_of_member.c, through an array element
// (`&arr[i].field`) and a dereferenced pointer-to-struct
// (`&pp->field`), not just a plain struct variable.
struct pt {
    int x;
    int y;
};

struct pt arr[3];

int main() {
    int *p;
    struct pt *pp;

    arr[1].x = 9;
    pp = &arr[1];
    p = &pp->x;
    *p = 42;

    return arr[1].x;
}
