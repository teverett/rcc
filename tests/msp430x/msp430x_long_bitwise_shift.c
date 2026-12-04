// `long` bitwise ops and shifts by both a constant and a runtime count, exercising
// genWideBitwise()/genWideShift()'s own real ADDC/SUBC/RLA/RLC/RRC/RRA word-chaining (see
// Msp430xCodegen.cpp's own class comment).
// EXPECT: 0

long and_l(long a, long b) { return a & b; }
long or_l(long a, long b) { return a | b; }
long xor_l(long a, long b) { return a ^ b; }
long shl_l(long a, int n) { return a << n; }
long shr_l(long a, int n) { return a >> n; }
unsigned long ushr_l(unsigned long a, int n) { return a >> n; }

int main() {
    long a = and_l(0x0F0F0F0FL, 0x00FFFF00L);  // 0x000F0F00
    long b = or_l(0x0F000000L, 0x00000FFFL);   // 0x0F000FFF
    long c = xor_l(0x12345678L, 0x0000FFFFL);  // 0x1234A987
    long d = shl_l(1L, 20);                     // 0x00100000
    long e = shr_l(-65536L, 4);                 // -4096 (sign-preserving)
    unsigned long f = ushr_l(0xFFFF0000UL, 16); // 0x0000FFFF

    long result = (a - 0x000F0F00L) + (b - 0x0F000FFFL) + (c - 0x1234A987L) +
                  (d - 0x00100000L) + (e + 4096L) + (long)(f - 0xFFFFUL);
    return (int)result;
}
