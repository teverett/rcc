// EXPECT: 1
// Initialized globals - a scalar, an array and a struct - all keep a ROM copy of their initial
// value and get a Work RAM reservation the entry sequence's ram-init routine copies that ROM
// copy into before `main` runs (see SM83Codegen.cpp's own declareGlobal()/emitRamInit(), and
// SM83GameboyEntry.h's own startup sequence). An uninitialized global gets no ROM copy at all,
// only the Work RAM reservation, which the entry sequence's own startup loop zero-fills.
struct Point {
    int x;
    int y;
};

int counter = 42;
int table[5] = {10, 20, 30, 40, 50};
struct Point origin;  // no struct initializer exists in this subset - zero-filled, like any global
int zeroed;

int main() {
    int ok;
    origin.x = 3;
    origin.y = 4;
    ok = 1;
    ok = ok && (counter == 42);
    ok = ok && (table[0] == 10 && table[4] == 50);
    ok = ok && (origin.x == 3 && origin.y == 4);
    ok = ok && (zeroed == 0);
    counter = counter + 1;
    table[0] = table[0] + table[4];
    origin.x = origin.x + origin.y;
    zeroed = zeroed + 1;
    ok = ok && (counter == 43 && table[0] == 60 && origin.x == 7 && zeroed == 1);
    return ok;
}
