// EXPECT: 692
// Linked with data_lib.c: globals and a function-address table addressed from their own object
// and from another object (absolute-address relocations, including `dw` data words).
int counter = 100;
int table[3] = {1, 2, 3};
int bump(int by);
int read_counter();

int forty_two() { return 42; }
int ops[1] = {forty_two};

int main() {
    bump(50);
    return read_counter() + table[2] * 100 + (ops[0])() + 200;
}
