// EXPECT: 15
// Indexing through a plain int (or pointer) variable holding an address: the index must be
// added to the variable's value, for a local and a global variable alike.
int arr[4] = { 10, 20, 30, 40 };
int gp;
int main() {
    int ok = 0;
    int p;
    int *q;
    p = &arr[0];
    if (p[2] == 30) ok += 1;
    q = &arr[1];
    if (q[2] == 40) ok += 2;
    gp = &arr[0];
    if (gp[3] == 40) ok += 4;
    p[1] = 99;
    if (arr[1] == 99) ok += 8;
    return ok;
}
