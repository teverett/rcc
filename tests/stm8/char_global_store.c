// EXPECT: 1
// A `char` global is one byte of RAM: storing to it leaves its neighbours alone, and reading it
// sign- or zero-extends just that byte.
char a = 5;
char b = 9;
unsigned char c = 200;
int after = 1234;
int main() {
    a = 7;
    if (a != 7 || b != 9) return 0;
    b = -3;
    if (a != 7 || b != -3 || c != 200 || after != 1234) return 0;
    c = 255;
    if (c != 255 || after != 1234) return 0;
    return 1;
}
