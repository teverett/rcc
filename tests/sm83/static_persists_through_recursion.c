// EXPECT: 1
// A `static` local is a fixed memory cell (like a global), never part of the per-call frame -
// this checks that a recursive function's own static counter persists correctly across nested
// activations that each get their own fresh `fp`-anchored frame (see SM83Codegen.h's own header
// comment on how that frame pointer works).
int countdown(int n) {
    static int calls = 0;
    calls = calls + 1;
    if (n <= 0) return calls;
    return countdown(n - 1);
}

int main() {
    return countdown(9) == 10;
}
