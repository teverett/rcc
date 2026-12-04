// `unsigned long` arithmetic and comparisons at the very top of its range, exercising this
// backend's own carry-propagating ADD/ADDC (no software carry-recovery dance needed - see
// Msp430xCodegen.cpp's own genWideAdd() comment) and unsigned wide compare path.
// EXPECT: 0

unsigned long add_ul(unsigned long a, unsigned long b) { return a + b; }
unsigned long sub_ul(unsigned long a, unsigned long b) { return a - b; }

int main() {
    unsigned long a = add_ul(0xFFFFFFFFUL, 1UL);         // wraps to 0
    unsigned long b = add_ul(0xFFFF0000UL, 0x0000FFFFUL); // 0xFFFFFFFF
    unsigned long c = sub_ul(0UL, 1UL);                    // wraps to 0xFFFFFFFF
    unsigned long d = sub_ul(0x80000000UL, 0x7FFFFFFFUL);  // 1

    int ok = (a == 0UL) && (b == 0xFFFFFFFFUL) && (c == 0xFFFFFFFFUL) && (d == 1UL) &&
             (0xFFFFFFFFUL > 0UL) && !(0UL > 0xFFFFFFFFUL);
    return ok ? 0 : 1;
}
