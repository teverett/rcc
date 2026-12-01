// EXPECT: 77
// Runs every data-processing group through an asm block on the Cortex-M3 and checks each result
// from C: logical (and/bic/orr/orn/eor), carry arithmetic (adc/sbc), add/sub/rsb/neg/mvn, the
// 12-bit addw/subw, modified-immediate and high-register mov, shifts by immediate and rrx, and
// the compare/test instructions (tst/teq/cmn/cmp) feeding IT-block conditional adds.
int r[20];

int main() {
    asm {
        movw r4, g_r
        movt r4, g_r
        movw r0, 0x00ff
        movt r0, 0x0f0f
        movs r1, 0x3c
        ands r2, r0, r1
        str r2, [r4]
        bic r2, r0, 0xf
        str r2, [r4+4]
        orn r2, r1, r0
        str r2, [r4+8]
        eor r2, r0, r0, lsl 4
        str r2, [r4+12]
        cmp r1, r1
        adc r2, r1, r1
        str r2, [r4+16]
        cmp r1, r0
        sbc r2, r0, r1
        str r2, [r4+20]
        rsb r2, r1, 0x100
        str r2, [r4+24]
        negs r2, r1
        str r2, [r4+28]
        mvn r2, r1
        str r2, [r4+32]
        addw r2, r1, 4095
        str r2, [r4+36]
        subw r2, r1, 0x3d
        str r2, [r4+40]
        lsl r2, r0, 4
        str r2, [r4+44]
        movw r3, 0x8000
        movt r3, 0x8000
        asr r2, r3, 4
        str r2, [r4+48]
        ror r2, r0, 8
        str r2, [r4+52]
        cmp r1, r1
        rrx r2, r1
        str r2, [r4+56]
        movs r2, 0
        tst r0, r1
        it ne
        addne r2, r2, 1
        teq r1, 0x3c
        it eq
        addeq r2, r2, 2
        cmn r1, 0xffffffc4
        it eq
        addeq r2, r2, 4
        cmp r0, r1
        ite hi
        addhi r2, r2, 8
        addls r2, r2, 16
        str r2, [r4+60]
        mov.w r2, 0xab00ab00
        str r2, [r4+64]
        mov r8, r0
        mov r2, r8
        str r2, [r4+68]
        orr r2, r1, 0x80000000
        str r2, [r4+72]
        sub r2, r0, r1, lsr 2
        str r2, [r4+76]
    }
    if (r[0] != 0x3cu) return 1;
    if (r[1] != 0x0f0f00f0u) return 2;
    if (r[2] != 0xf0f0ff3cu) return 3;
    if (r[3] != 0xffff0f0fu) return 4;
    if (r[4] != 0x79u) return 5;
    if (r[5] != 0x0f0f00c2u) return 6;
    if (r[6] != 0xc4u) return 7;
    if (r[7] != -60) return 8;
    if (r[8] != 0xffffffc3u) return 9;
    if (r[9] != 0x103bu) return 10;
    if (r[10] != -1) return 11;
    if (r[11] != 0xf0f00ff0u) return 12;
    if (r[12] != 0xf8000800u) return 13;
    if (r[13] != 0xff0f0f00u) return 14;
    if (r[14] != 0x8000001eu) return 15;
    if (r[15] != 15) return 16;
    if (r[16] != 0xab00ab00u) return 17;
    if (r[17] != 0x0f0f00ffu) return 18;
    if (r[18] != 0x8000003cu) return 19;
    if (r[19] != 0x0f0f00f0u) return 20;
    return 77;
}
