// EXPECT: 5
// A void function called through a function pointer returns normally.
int g;
void set5() { g = 5; }
int get() { return g; }

int main() {
    int p = &set5;
    int q = &get;
    (p)();
    return (q)();
}
