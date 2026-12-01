// DAA after a BCD addition: 0x38 + 0x45 adjusts to 0x83, and 0x99 + 0x01 adjusts to 0x00 with
// carry out (captured by ACI 0). Result 0x83 * 10 + carry = 1311.
// CORE: z80
// EXPECT: 1311
unsigned char sum;
unsigned char carry;

int main() {
#if defined(__8080__)
    asm {
        mvi a, 0x38
        adi 0x45
        daa
        sta g_sum
        mvi a, 0x99
        adi 0x01
        daa
        mvi a, 0
        aci 0
        sta g_carry
    }
#endif
    return sum * 10 + carry;
}
