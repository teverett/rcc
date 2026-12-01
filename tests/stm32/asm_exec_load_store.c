// EXPECT: 77
// Runs the load/store groups through an asm block on the Cortex-M3 against C globals: str/ldr
// with immediate, negative, pre-indexed writeback, post-indexed and scaled-register offsets,
// strb/strh and every ldrb/ldrh/ldrsb/ldrsh form, strd/ldrd, the unprivileged ldrt/strt,
// stm/ldm/stmdb/ldmdb with writeback, push/pop register lists, pld/pli, and the exclusive
// ldrex/strex family (a strex after clrex must fail).
int m[8];
int r[12];

int main() {
    asm {
        movw r4, g_m
        movt r4, g_m
        movw r5, g_r
        movt r5, g_r
        movs r0, 11
        str r0, [r4]
        movs r0, 22
        str.w r0, [r4+4]
        movs r0, 33
        str r0, wb [r4+8]
        movs r0, 44
        str r0, [r4], 4
        movs r0, 55
        str r0, [r4-4]
        movs r1, 2
        movs r0, 66
        str r0, [r4+r1 lsl 2]
        strd r0, r1, [r4+8]
        movs r0, 0x11
        strb r0, [r4+16]
        movw r0, 0x8233
        strh r0, [r4+18]
        movs r0, 0xf0
        strb r0, [r4+17]
        ldr r2, [r4-12]
        ldr r3, [r4], -12
        adds r2, r2, r3
        ldr r3, wb [r4+4]
        adds r2, r2, r3
        ldr r3, [r4+4]
        adds r2, r2, r3
        str r2, [r5]
        movs r1, 4
        ldr r2, [r4+r1 lsl 2]
        str r2, [r5+4]
        ldrd r2, r3, [r4+16]
        str r2, [r5+8]
        str r3, [r5+12]
        ldrb r2, [r4+25]
        str r2, [r5+16]
        ldrsb r2, [r4+25]
        str r2, [r5+20]
        ldrh r2, [r4+26]
        str r2, [r5+24]
        movs r1, 26
        ldrsh r2, [r4+r1]
        str r2, [r5+28]
        pld [r4]
        pli [r4+4]
        movs r0, 99
        strt r0, [r4]
        ldrt r2, [r4]
        str r2, [r5+32]
        movw r4, g_m
        movt r4, g_m
        movs r0, 1
        movs r1, 2
        movs r2, 3
        stm wb r4, r0-r2
        movs r0, 0
        movs r1, 0
        movs r2, 0
        ldmdb wb r4, r0-r2
        adds r0, r0, r1
        adds r0, r0, r2
        push r0, r1, r2
        pop r3, r6, r8
        adds r0, r0, r3
        adds r0, r0, r6
        add r0, r0, r8
        movs r3, 4
        adds r4, r4, 8
        stmdb r4, r0, r3
        subs r6, r4, 8
        ldm r6, r1, r2
        subs r4, r4, 8
        cmp r1, r0
        it eq
        addeq r1, r1, r2
        str r1, [r5+36]
        ldrex r0, [r4]
        adds r0, r0, 1
        strex r1, r0, [r4]
        adds r6, r4, 1
        ldrexb r2, [r6]
        strexb r3, r2, [r6]
        add r1, r1, r3, lsl 1
        adds r6, r4, 2
        ldrexh r2, [r6]
        strexh r3, r2, [r6]
        add r1, r1, r3, lsl 2
        ldrex r2, [r4+4]
        clrex
        strex r3, r2, [r4+4]
        add r1, r1, r3, lsl 3
        str r1, [r5+40]
        ldr r0, [r4]
        str r0, [r5+44]
    }
    if (m[1] != 4 || m[2] != 3 || m[5] != 66 || m[6] != 2) return 1;
    if (r[0] != 11 + 22 + 55) return 2;
    if (r[1] != 66) return 3;
    if (r[2] != 66 || r[3] != 2) return 4;
    if (m[7] != 0x8233f011u) return 5;
    if (r[4] != 0xf0 || r[5] != -16) return 6;
    if (r[6] != 0x8233 || r[7] != -32205) return 7;
    if (r[8] != 99) return 8;
    if (r[9] != 17 + 4) return 9;
    if (r[10] != 8) return 10;
    if (r[11] != 18) return 11;
    return 77;
}
