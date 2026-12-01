// EXPECT: 1
// The first global's address is never 0, so a pointer to it is not a null pointer.
int first;
int second;

int main() {
    int *p = &first;
    int *q = &second;
    if (p == 0) return 0;
    if (!p) return 0;
    if (p == q) return 0;
    *p = 7;
    return first == 7;
}
