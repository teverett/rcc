// 8008 RET and the eight conditional returns, MCS-8 (RFc/RTc) and 8080 (RNC/RZ/...) spellings.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0x07 0x03 0x23 0x0B 0x2B 0x13 0x33 0x1B 0x3B 0x03 0x0B 0x13 0x1B 0x23 0x2B 0x33 0x3B
int main() {
#if defined(__8008__)
    asm {
        ret
        rfc
        rtc
        rfz
        rtz
        rfs
        rts
        rfp
        rtp
        rnc
        rnz
        rp
        rpo
        rc
        rz
        rm
        rpe
    }
#endif
    return 0;
}
