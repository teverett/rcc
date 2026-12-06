// EXPECT: 156
// Regression: a compound assignment used to convert its right-hand side to the left-hand
// side's own type *before* the operation, instead of computing in the usual-arithmetic-
// conversion common type and only converting the result. `uc /= -2` narrowed -2 to an unsigned
// char (254) first, dividing 200/254 = 0, instead of promoting uc to int and dividing
// 200/-2 = -100 (C requires this), then truncating -100 back to unsigned char = 156.
int main() {
    unsigned char uc = 200;
    uc /= -2;
    return uc;
}
