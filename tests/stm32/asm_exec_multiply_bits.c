// EXPECT: 77
// Runs the multiply, long multiply, hardware divide, saturate, bitfield, extend and byte-reverse
// groups through an asm block on the Cortex-M3 and checks each result from C: mul/mla/mls,
// smull/umull/smlal/umlal, sdiv (truncating toward zero) and udiv, ssat/usat with the Q flag read
// back through mrs, sbfx/ubfx/bfi/bfc, sxtb/sxth/uxtb/uxth with rotation, rev/rev16/revsh/rbit/clz.
int r[31];

int main() {
    asm {
        movw r4, g_r
        movt r4, g_r
        movs r0, 7
        movw r1, 0xfffd
        movt r1, 0xffff
        mul r2, r0, r1
        str r2, [r4]
        mla r2, r0, r1, r0
        str r2, [r4+4]
        mls r2, r0, r1, r0
        str r2, [r4+8]
        smull r2, r3, r0, r1
        str r2, [r4+12]
        str r3, [r4+16]
        umull r2, r3, r1, r1
        str r2, [r4+20]
        str r3, [r4+24]
        movs r2, 1
        movs r3, 0
        smlal r2, r3, r0, r1
        str r2, [r4+28]
        str r3, [r4+32]
        mov.w r2, 0xffffffff
        movs r3, 0
        umlal r2, r3, r0, r0
        str r2, [r4+36]
        str r3, [r4+40]
        mvn r5, 6
        movs r6, 2
        sdiv r2, r5, r6
        str r2, [r4+44]
        udiv r2, r5, r6
        str r2, [r4+48]
        movw r8, 1000
        ssat r2, 8, r8
        str r2, [r4+52]
        mrs r3, apsr
        ubfx r3, r3, 27, 1
        str r3, [r4+56]
        usat r2, 4, r5
        str r2, [r4+60]
        usat r2, 4, r8
        str r2, [r4+64]
        movw r3, 0x0af0
        sbfx r2, r3, 4, 8
        str r2, [r4+68]
        ubfx r2, r3, 4, 8
        str r2, [r4+72]
        mov.w r2, 0xffffffff
        bfi r2, r0, 8, 4
        str r2, [r4+76]
        bfc r2, 0, 16
        str r2, [r4+80]
        movw r3, 0x80ff
        movt r3, 0x12f4
        sxtb r2, r3
        str r2, [r4+84]
        sxth r2, r3
        str r2, [r4+88]
        uxtb r2, r3, ror 8
        str r2, [r4+92]
        sxtb r2, r3, ror 16
        str r2, [r4+96]
        uxth r2, r3, ror 16
        str r2, [r4+100]
        rev r2, r3
        str r2, [r4+104]
        rev16 r2, r3
        str r2, [r4+108]
        revsh r2, r3
        str r2, [r4+112]
        rbit r2, r0
        str r2, [r4+116]
        clz r2, r0
        str r2, [r4+120]
    }
    if (r[0] != -21) return 1;
    if (r[1] != -14) return 2;
    if (r[2] != 28) return 3;
    if (r[3] != -21 || r[4] != -1) return 4;
    if (r[5] != 9 || r[6] != 0xfffffffau) return 5;
    if (r[7] != -20 || r[8] != -1) return 6;
    if (r[9] != 0x30 || r[10] != 1) return 7;
    if (r[11] != -3) return 8;
    if (r[12] != 0x7ffffffcu) return 9;
    if (r[13] != 127 || r[14] != 1) return 10;
    if (r[15] != 0 || r[16] != 15) return 11;
    if (r[17] != -81 || r[18] != 0xaf) return 12;
    if (r[19] != 0xfffff7ffu || r[20] != 0xffff0000u) return 13;
    if (r[21] != -1 || r[22] != 0xffff80ffu) return 14;
    if (r[23] != 0x80 || r[24] != -12 || r[25] != 0x12f4) return 15;
    if (r[26] != 0xff80f412u || r[27] != 0xf412ff80u || r[28] != -128) return 16;
    if (r[29] != 0xe0000000u || r[30] != 29) return 17;
    return 77;
}
