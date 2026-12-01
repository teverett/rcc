// 8008 accumulator rotates RLC/RRC/RAL/RAR (00 0RR 010).
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0x02 0x0A 0x12 0x1A
int main() {
#if defined(__8008__)
    asm {
        rlc
        rrc
        ral
        rar
    }
#endif
    return 0;
}
