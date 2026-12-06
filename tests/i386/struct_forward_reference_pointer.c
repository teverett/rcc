// EXPECT: 13
// Same underlying bug as struct_self_referential_pointer.c, but for a forward reference instead
// of a self-reference: `struct engine` names `struct car` via a pointer field before `struct
// car` is textually defined, and `struct car` in turn points back to `struct engine` - a mutual
// pointer cycle neither struct could express at all if every member's tag had to already be
// fully registered.
struct engine {
    int horsepower;
    struct car *owner;
};

struct car {
    int wheels;
    struct engine *motor;
};

int main() {
    struct engine e;
    struct car c;
    e.horsepower = 5;
    e.owner = &c;
    c.wheels = 4;
    c.motor = &e;
    return c.motor->horsepower + c.wheels + e.owner->wheels;
}
