// PDP-11 traps and processor control: EMT and TRAP (with and without a code, read back by the
// handler from the trapping word), BPT, IOT, RTI and RTT through vectors 014/020/030/034, SPL,
// MFPI/MTPI/MFPD/MTPD (previous mode = kernel), RESET, and WAIT (encoding only: it waits for an
// interrupt that never comes).
// EXPECT_WORDS: 104000
// EXPECT_WORDS: 104377
// EXPECT_WORDS: 104400
// EXPECT_WORDS: 104412
// EXPECT_WORDS: 000003
// EXPECT_WORDS: 000004
// EXPECT_WORDS: 000002
// EXPECT_WORDS: 000006
// EXPECT_WORDS: 000235
// EXPECT_WORDS: 000005
// EXPECT_WORDS: 000001
// EXPECT_REG: r0 000000
int out[12];
int want[12] = {255, 268, 1, 1, 15, 15, 0240, 1234, 1234, 4321, 5, 0};
int x;
int y;
int z;
int main() {
    int i;
#if defined(__PDP11__)
    asm {
        mov #trap_emt,@#030
        clr @#032
        mov #trap_trap,@#034
        clr @#036
        mov #trap_bpt,@#014
        clr @#016
        mov #trap_iot,@#020
        clr @#022
        clr r4
        emt
        emt 0377
        mov r4,g_out
        clr r4
        trap
        trap 10
        trap 0377
        mov r4,g_out+2
        clr r3
        bpt
        mov r3,g_out+4
        clr r3
        iot
        mov r3,g_out+6
        mov #017,-(sp)
        mov #rti_land,-(sp)
        rti
        halt
rti_land:
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+8
        mov #017,-(sp)
        mov #rtt_land,-(sp)
        rtt
        halt
rtt_land:
        mov @#0177776,r1
        bic #0177760,r1
        mov r1,g_out+10
        spl 5
        mov @#0177776,r1
        bic #0177437,r1
        mov r1,g_out+12
        spl 0
        mov #1234,g_x
        mfpi g_x
        mov (sp)+,g_out+14
        mfpd g_x
        mtpi g_y
        mov g_y,g_out+16
        mov #4321,-(sp)
        mtpd g_z
        mov g_z,g_out+18
        mov #5,r1
        mfpi r1
        mov (sp)+,g_out+20
        reset
        br trap_done
        wait
trap_emt:
        mov (sp),r1
        mov -2(r1),r1
        bic #0177400,r1
        add r1,r4
        rti
trap_trap:
        mov (sp),r1
        mov -2(r1),r1
        bic #0177400,r1
        add r1,r4
        inc r4
        rti
trap_bpt:
        inc r3
        rtt
trap_iot:
        inc r3
        rti
trap_done:
    }
#endif
    for (i = 0; i < 12; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
