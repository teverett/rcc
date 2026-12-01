// EXPECT: 9
// Globals named only in a local array's initializer stay alive under --optimize's unused
// global elimination.
int x = 4;
int y = 5;

int main() {
    int t[2] = {x, y};
    int *p = t[0];
    int *q = t[1];
    return *p + *q;
}
