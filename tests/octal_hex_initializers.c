// EXPECT: 1
// Octal (leading 0) and hex (0x) constants in global array initializers, global scalar
// initializers and case labels keep their C values.
int ga[4] = {010, 0x1F, 7, -010};
int gs = 017;
int gh = 0x2A;

int classify(int x) {
    switch (x) {
        case 010:
            return 1;
        case 0x20:
            return 2;
        case -0x3:
            return 3;
    }
    return 0;
}

int main() {
    if (ga[0] != 8) return 0;
    if (ga[1] != 31) return 0;
    if (ga[2] != 7) return 0;
    if (ga[3] != -8) return 0;
    if (gs != 15) return 0;
    if (gh != 42) return 0;
    if (classify(8) != 1) return 0;
    if (classify(32) != 2) return 0;
    if (classify(-3) != 3) return 0;
    if (classify(10) != 0) return 0;
    return 1;
}
