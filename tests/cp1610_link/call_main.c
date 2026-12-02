// EXPECT: 4321
// Linked with call_lib.c: a call into another object (a J/JSR relocation) whose callee also
// calls back into this object.
int scale(int v);

int helper_in_main(int v) { return v + 1; }

int main() {
    return scale(431) - 0;
}
