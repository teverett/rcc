// EXPECT: 1
// Shifts by constant and variable counts, signed/unsigned, including the 32-bit-wide path
// (genWideShift's bit-serial loop).
int main() {
    int x = 1;
    int shift = 4;
    unsigned int ux = 0x8000u;
    int neg = -16;
    unsigned long ulx = 0x80000000UL;
    unsigned long ulshift = 1UL;

    if ((x << 4) != 16) return 0;
    if ((x << shift) != 16) return 0;
    if ((ux >> 1) != 0x4000u) return 0;
    if ((neg >> 2) != -4) return 0;          // arithmetic (sign-extending) shift
    if (((unsigned int)neg >> 1) != 0x7FF8u) return 0;  // logical shift of the same bit pattern
    if ((ulshift << 31) != 0x80000000UL) return 0;
    if ((ulx >> 4) != 0x08000000UL) return 0;

    return 1;
}
