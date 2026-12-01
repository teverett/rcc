// EXPECT: 1
// 0u - 1u is UINT_MAX on every target, which compares above 1u and halves to a positive
// value. Under --optimize the constant folder must not turn it into a signed -1 first.
int main() {
    if (!((0u - 1u) > 1u)) return 0;
    if (!((0u - 1u) / 2u > 0u)) return 0;
    return 1;
}
