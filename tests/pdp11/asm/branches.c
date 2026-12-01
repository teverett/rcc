// Every PDP-11 conditional branch (and the BHIS/BLO spellings of BCC/BCS) against all 16 N/Z/V/C
// combinations, set by writing the PSW at 0177776; each combination's taken-branch bitmask is
// compared with the handbook's branch conditions. Then each condition-code operator
// (NOP, CLC, CLV, CLZ, CLN, CCC, SEC, SEV, SEZ, SEN, SCC) is checked by its effect on the PSW.
// EXPECT_WORDS: 000240 000241 000242 000244 000250 000257 000261 000262 000264 000270 000277
// EXPECT_REG: r0 000000
int out[16];
int out2[16];
int cc[11];
int want[16] = {10923, 19243, 13515, 21835, 21165, 21293, 21709, 21837, 13491, 21811, 10963, 19283, 21685, 21813, 21205, 21333};
int want2[16] = {1, 2, 1, 2, 1, 2, 1, 2, 1, 2, 1, 2, 1, 2, 1, 2};
int wantcc[11] = {5, 14, 13, 11, 7, 0, 1, 2, 4, 8, 15};
int main() {
    int i;
#if defined(__PDP11__)
    asm {
        mov #g_out,r2
        mov #g_out2,r0
        clr r3
br_loop:
        clr r4
        clr r1
        mov r3,@#0177776
        br brt_br
        br brn_br
brt_br:
        bis #1,r4
brn_br:
        mov r3,@#0177776
        bne brt_bne
        br brn_bne
brt_bne:
        bis #2,r4
brn_bne:
        mov r3,@#0177776
        beq brt_beq
        br brn_beq
brt_beq:
        bis #4,r4
brn_beq:
        mov r3,@#0177776
        bpl brt_bpl
        br brn_bpl
brt_bpl:
        bis #8,r4
brn_bpl:
        mov r3,@#0177776
        bmi brt_bmi
        br brn_bmi
brt_bmi:
        bis #16,r4
brn_bmi:
        mov r3,@#0177776
        bvc brt_bvc
        br brn_bvc
brt_bvc:
        bis #32,r4
brn_bvc:
        mov r3,@#0177776
        bvs brt_bvs
        br brn_bvs
brt_bvs:
        bis #64,r4
brn_bvs:
        mov r3,@#0177776
        bcc brt_bcc
        br brn_bcc
brt_bcc:
        bis #128,r4
brn_bcc:
        mov r3,@#0177776
        bcs brt_bcs
        br brn_bcs
brt_bcs:
        bis #256,r4
brn_bcs:
        mov r3,@#0177776
        bge brt_bge
        br brn_bge
brt_bge:
        bis #512,r4
brn_bge:
        mov r3,@#0177776
        blt brt_blt
        br brn_blt
brt_blt:
        bis #1024,r4
brn_blt:
        mov r3,@#0177776
        bgt brt_bgt
        br brn_bgt
brt_bgt:
        bis #2048,r4
brn_bgt:
        mov r3,@#0177776
        ble brt_ble
        br brn_ble
brt_ble:
        bis #4096,r4
brn_ble:
        mov r3,@#0177776
        bhi brt_bhi
        br brn_bhi
brt_bhi:
        bis #8192,r4
brn_bhi:
        mov r3,@#0177776
        blos brt_blos
        br brn_blos
brt_blos:
        bis #16384,r4
brn_blos:
        mov r3,@#0177776
        bhis brt_bhis
        br brn_bhis
brt_bhis:
        bis #1,r1
brn_bhis:
        mov r3,@#0177776
        blo brt_blo
        br brn_blo
brt_blo:
        bis #2,r1
brn_blo:
        mov r4,(r2)+
        mov r1,(r0)+
        inc r3
        cmp r3,#16
        bge br_end
        jmp br_loop
br_end:
        br cc_start
        nop
        clc
        clv
        clz
        cln
        ccc
        sec
        sev
        sez
        sen
        scc
cc_start:
        mov #5,@#0177776
        nop
        mov @#0177776,g_cc
        mov #15,@#0177776
        clc
        mov @#0177776,g_cc+2
        mov #15,@#0177776
        clv
        mov @#0177776,g_cc+4
        mov #15,@#0177776
        clz
        mov @#0177776,g_cc+6
        mov #15,@#0177776
        cln
        mov @#0177776,g_cc+8
        mov #15,@#0177776
        ccc
        mov @#0177776,g_cc+10
        clr @#0177776
        sec
        mov @#0177776,g_cc+12
        clr @#0177776
        sev
        mov @#0177776,g_cc+14
        clr @#0177776
        sez
        mov @#0177776,g_cc+16
        clr @#0177776
        sen
        mov @#0177776,g_cc+18
        clr @#0177776
        scc
        mov @#0177776,g_cc+20
    }
#endif
    for (i = 0; i < 16; i++) {
        if (out[i] != want[i]) return i + 1;
        if (out2[i] != want2[i]) return i + 21;
    }
    for (i = 0; i < 11; i++) {
        if ((cc[i] & 15) != wantcc[i]) return i + 41;
    }
    return 0;
}
