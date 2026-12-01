// PIC16 bit-oriented instructions BCF/BSF/BTFSC/BTFSS (01 oobb bfff ffff), every bit number.
// EXPECT_WORDS: 0x1003 0x1083 0x1103 0x1183 0x1203 0x1283 0x1303 0x1383 0x13FF
// EXPECT_WORDS: 0x1403 0x1483 0x1503 0x1583 0x1603 0x1683 0x1703 0x1783 0x17FF
// EXPECT_WORDS: 0x1803 0x1883 0x1903 0x1983 0x1A03 0x1A83 0x1B03 0x1B83 0x1BFF
// EXPECT_WORDS: 0x1C03 0x1C83 0x1D03 0x1D83 0x1E03 0x1E83 0x1F03 0x1F83 0x1FFF
// EXPECT: 1191
int r;
int main() {
#if defined(__PIC16__)
    asm {
        goto skip
        bcf 0x03, 0
        bcf 0x03, 1
        bcf 0x03, 2
        bcf 0x03, 3
        bcf 0x03, 4
        bcf 0x03, 5
        bcf 0x03, 6
        bcf 0x03, 7
        bcf 0x7f, 7
        bsf 0x03, 0
        bsf 0x03, 1
        bsf 0x03, 2
        bsf 0x03, 3
        bsf 0x03, 4
        bsf 0x03, 5
        bsf 0x03, 6
        bsf 0x03, 7
        bsf 0x7f, 7
        btfsc 0x03, 0
        btfsc 0x03, 1
        btfsc 0x03, 2
        btfsc 0x03, 3
        btfsc 0x03, 4
        btfsc 0x03, 5
        btfsc 0x03, 6
        btfsc 0x03, 7
        btfsc 0x7f, 7
        btfss 0x03, 0
        btfss 0x03, 1
        btfss 0x03, 2
        btfss 0x03, 3
        btfss 0x03, 4
        btfss 0x03, 5
        btfss 0x03, 6
        btfss 0x03, 7
        btfss 0x7f, 7
skip:
        clrf g_r
        clrf g_r+1
        bsf g_r, 0
        bsf g_r, 2
        bsf g_r, 5
        bsf g_r, 7
        bcf g_r, 0
        bsf g_r+1, 2
        btfsc g_r, 0
        bsf g_r+1, 7
        btfss g_r, 7
        bsf g_r+1, 6
        btfsc g_r, 5
        bsf g_r, 0
        btfss g_r, 1
        bsf g_r, 1
    }
#endif
    return r;
}
