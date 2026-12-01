// EXPECT: 77
// Runs the control-flow groups through an asm block on the Cortex-M3: conditional branches on
// signed and unsigned conditions, cbz/cbnz, IT blocks with then/else slots, a bl/bx subroutine
// call, blx through a register built with adr, tbb/tbh jump tables, a conditional branch past the
// 16-bit range that the assembler widens, and PC-relative literal loads (ldr/ldrh/ldrsb from a label).
int r[10];

int main() {
    asm {
        movw r4, g_r
        movt r4, g_r
        movs r2, 0
        mov.w r0, 0xffffffff
        movs r1, 1
        cmp r0, r1
        blt ctl_lt
        adds r2, r2, 100
ctl_lt:
        cmp r0, r1
        bhi ctl_hi
        adds r2, r2, 100
ctl_hi:
        adds r2, r2, 1
        movs r3, 0
        cbz r3, ctl_z
        adds r2, r2, 100
ctl_z:
        cbnz r1, ctl_nz
        adds r2, r2, 100
ctl_nz:
        str r2, [r4]
        movs r2, 0
        cmp r1, 1
        itete eq
        addeq r2, r2, 1
        addne r2, r2, 2
        addeq r2, r2, 4
        addne r2, r2, 8
        cmp r1, 2
        ittt lt
        addlt r2, r2, 16
        addlt r2, r2, 32
        addlt r2, r2, 64
        str r2, [r4+4]
        movs r0, 5
        bl ctl_sub
        str r0, [r4+8]
        adr r3, ctl_sub
        orr r3, r3, 1
        movs r0, 9
        blx r3
        str r0, [r4+12]
        b ctl_after_sub
ctl_sub:
        add r0, r0, r0, lsl 1
        bx lr
ctl_after_sub:
        movs r0, 2
        tbb [pc+r0]
ctl_tbb:
        db 2, 4, 6, 8
        movs r2, 10
        b ctl_tbb_done
        movs r2, 20
        b ctl_tbb_done
        movs r2, 30
        b ctl_tbb_done
        movs r2, 40
ctl_tbb_done:
        str r2, [r4+16]
        movs r0, 1
        tbh [pc+r0 lsl 1]
        dh 2, 4
        movs r2, 50
        b ctl_tbh_done
        movs r2, 60
ctl_tbh_done:
        str r2, [r4+20]
        movs r2, 0
        cmp r2, 0
        beq ctl_far
        adds r2, r2, 100
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
ctl_far:
        adds r2, r2, 3
        str r2, [r4+24]
        ldr r0, ctl_lit
        str r0, [r4+28]
        ldrh r0, ctl_lit
        str r0, [r4+32]
        ldrsb r0, ctl_lit
        str r0, [r4+36]
        b ctl_end
        nop
ctl_lit:
        dw 0x123456f8
ctl_end:
    }
    if (r[0] != 1) return 1;
    if (r[1] != 1 + 4 + 16 + 32 + 64) return 2;
    if (r[2] != 15) return 3;
    if (r[3] != 27) return 4;
    if (r[4] != 30) return 5;
    if (r[5] != 60) return 6;
    if (r[6] != 3) return 7;
    if (r[7] != 0x123456f8u) return 8;
    if (r[8] != 0x56f8) return 9;
    if (r[9] != -8) return 10;
    return 77;
}
