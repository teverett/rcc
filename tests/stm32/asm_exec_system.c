// EXPECT: 77
// Runs the system, hint and barrier groups through an asm block on the Cortex-M3 (which starts in
// privileged Thread mode on the main stack): cpsid/cpsie i and f read back through primask and
// faultmask, msr/mrs on basepri, basepri_max, psp, control, msp (equal to sp), ipsr (0 in Thread
// mode) and the APSR flags, plus dmb/dsb/isb, nop, yield, sev followed by wfe (which returns at
// once because sev set the event register) and dbg.
int r[10];

int main() {
    asm {
        movw r4, g_r
        movt r4, g_r
        cpsid i
        mrs r0, primask
        cpsie i
        mrs r1, primask
        add r0, r0, r1, lsl 1
        str r0, [r4]
        cpsid f
        mrs r0, faultmask
        cpsie f
        mrs r1, faultmask
        add r0, r0, r1, lsl 1
        str r0, [r4+4]
        movs r1, 0x40
        msr basepri, r1
        mrs r0, basepri
        movs r1, 0x20
        msr basepri_max, r1
        mrs r2, basepri
        add r0, r0, r2, lsl 8
        movs r1, 0
        msr basepri, r1
        str r0, [r4+8]
        movw r1, 0x1000
        movt r1, 0x2000
        msr psp, r1
        mrs r0, psp
        str r0, [r4+12]
        mrs r0, control
        str r0, [r4+16]
        mrs r0, msp
        mov r1, sp
        subs r0, r0, r1
        str r0, [r4+20]
        mrs r0, ipsr
        str r0, [r4+24]
        movs r1, 0
        movt r1, 0xa000
        msr apsr_nzcvq, r1
        mrs r0, apsr
        it mi
        addmi r0, r0, 1
        str r0, [r4+28]
        dmb sy
        dsb
        isb
        nop
        yield
        sev
        wfe
        dbg 3
        movs r0, 1
        str r0, [r4+32]
    }
    if (r[0] != 1) return 1;
    if (r[1] != 1) return 2;
    if (r[2] != 0x2040) return 3;
    if (r[3] != 0x20001000u) return 4;
    if (r[4] != 0) return 5;
    if (r[5] != 0) return 6;
    if (r[6] != 0) return 7;
    if (r[7] != 0xa0000001u) return 8;
    if (r[8] != 1) return 9;
    return 77;
}
