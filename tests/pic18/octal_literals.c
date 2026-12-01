// EXPECT: 1
// Octal constants in a global initializer, a case label, an enum value and an array size.
enum Oct { E = 017 };
int g = 010;
char buf[010];
char after;
int main() {
    int x = 012;
    buf[7] = 3;
    switch (x) {
        case 012:
            return g == 8 && E == 15 && buf[7] == 3 && &after - &buf[0] == 8 && 0777 == 511;
    }
    return 0;
}
