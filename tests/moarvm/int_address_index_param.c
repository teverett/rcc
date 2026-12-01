// EXPECT: 10
// p[i] on a plain int holding an address indexes from the address p holds, not from p's own
// storage - here through a parameter.
int arr[4];

int sum(int p) { return p[0] + p[1] + p[2] + p[3]; }

int main() {
    arr[0] = 1;
    arr[1] = 2;
    arr[2] = 3;
    arr[3] = 4;
    return sum(&arr[0]);
}
