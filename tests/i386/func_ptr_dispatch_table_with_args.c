// EXPECT: 1
// The dispatch-table idiom (tests/func_ptr_table_literal.c), now with
// real arguments at the call site instead of just a bare 0-argument
// `(table[i])()`.
int doubleIt(int x) { return x * 2; }
int tripleIt(int x) { return x * 3; }

int dispatch(int which, int x) {
    int table[2];
    table[0] = &doubleIt;
    table[1] = &tripleIt;
    return (table[which])(x);
}

int main() {
    if (dispatch(0, 5) != 10) return 0;
    if (dispatch(1, 5) != 15) return 0;
    return 1;
}
