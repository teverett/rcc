// EXPECT: 441
// A `long` constant narrowed to unsigned char / signed char keeps its low byte.
int main() {
    unsigned char c = 65836;
    signed char d = 98559;
    return c * 10 + (d == -1);
}
