// Every branch and control instruction: the 16 conditional branches (with their BNEQU/BEQLU/
// BCC/BCS aliases), each both taken and not taken after CMPL or an overflowing ADDL3; BRB/BRW;
// BSBB/BSBW/JSB with RSB; JMP; the jbr/j<cc> pseudo-instructions; ACBB/ACBW/ACBL loops (counting
// up and down), AOBLSS/AOBLEQ, SOBGEQ/SOBGTR; and CASEB/CASEW/CASEL dispatch, including a selector
// outside the table falling through.
// EXPECT_BYTES: d1 01 02 12
// EXPECT_BYTES: f1 07 02 52
// EXPECT_BYTES: f2 0a 53
// EXPECT_BYTES: cf 51 00 02
// EXPECT_REG: r0 00000000
int out[16];
int want[16] = {0xFFFF, 0, 0x7, 16, 55, 30, 10, 11, 6, 5,
                201, 202, 203, 202, 0x3FF, 2};
int main() {
    int i;
#if defined(__VAX__)
    asm {
        clrl r6
        clrl r7
        cmpl #1,#2
        bneq bneq_t
        brb bneq_t_x
    bneq_t: bisl2 #0x1,r6
    bneq_t_x:
        cmpl #3,#3
        bneq bneq_n
        brb bneq_n_x
    bneq_n: bisl2 #0x1,r7
    bneq_n_x:
        cmpl #1,#2
        bnequ bnequ_t
        brb bnequ_t_x
    bnequ_t: bisl2 #0x2,r6
    bnequ_t_x:
        cmpl #3,#3
        bnequ bnequ_n
        brb bnequ_n_x
    bnequ_n: bisl2 #0x2,r7
    bnequ_n_x:
        cmpl #3,#3
        beql beql_t
        brb beql_t_x
    beql_t: bisl2 #0x4,r6
    beql_t_x:
        cmpl #1,#2
        beql beql_n
        brb beql_n_x
    beql_n: bisl2 #0x4,r7
    beql_n_x:
        cmpl #3,#3
        beqlu beqlu_t
        brb beqlu_t_x
    beqlu_t: bisl2 #0x8,r6
    beqlu_t_x:
        cmpl #1,#2
        beqlu beqlu_n
        brb beqlu_n_x
    beqlu_n: bisl2 #0x8,r7
    beqlu_n_x:
        cmpl #5,#-1
        bgtr bgtr_t
        brb bgtr_t_x
    bgtr_t: bisl2 #0x10,r6
    bgtr_t_x:
        cmpl #-1,#5
        bgtr bgtr_n
        brb bgtr_n_x
    bgtr_n: bisl2 #0x10,r7
    bgtr_n_x:
        cmpl #-1,#5
        bleq bleq_t
        brb bleq_t_x
    bleq_t: bisl2 #0x20,r6
    bleq_t_x:
        cmpl #5,#-1
        bleq bleq_n
        brb bleq_n_x
    bleq_n: bisl2 #0x20,r7
    bleq_n_x:
        cmpl #5,#5
        bgeq bgeq_t
        brb bgeq_t_x
    bgeq_t: bisl2 #0x40,r6
    bgeq_t_x:
        cmpl #-1,#5
        bgeq bgeq_n
        brb bgeq_n_x
    bgeq_n: bisl2 #0x40,r7
    bgeq_n_x:
        cmpl #-1,#5
        blss blss_t
        brb blss_t_x
    blss_t: bisl2 #0x80,r6
    blss_t_x:
        cmpl #5,#5
        blss blss_n
        brb blss_n_x
    blss_n: bisl2 #0x80,r7
    blss_n_x:
        cmpl #-1,#5
        bgtru bgtru_t
        brb bgtru_t_x
    bgtru_t: bisl2 #0x100,r6
    bgtru_t_x:
        cmpl #5,#-1
        bgtru bgtru_n
        brb bgtru_n_x
    bgtru_n: bisl2 #0x100,r7
    bgtru_n_x:
        cmpl #5,#-1
        blequ blequ_t
        brb blequ_t_x
    blequ_t: bisl2 #0x200,r6
    blequ_t_x:
        cmpl #-1,#5
        blequ blequ_n
        brb blequ_n_x
    blequ_n: bisl2 #0x200,r7
    blequ_n_x:
        cmpl #-1,#-1
        bgequ bgequ_t
        brb bgequ_t_x
    bgequ_t: bisl2 #0x400,r6
    bgequ_t_x:
        cmpl #5,#-1
        bgequ bgequ_n
        brb bgequ_n_x
    bgequ_n: bisl2 #0x400,r7
    bgequ_n_x:
        cmpl #-1,#5
        bcc bcc_t
        brb bcc_t_x
    bcc_t: bisl2 #0x800,r6
    bcc_t_x:
        cmpl #5,#-1
        bcc bcc_n
        brb bcc_n_x
    bcc_n: bisl2 #0x800,r7
    bcc_n_x:
        cmpl #5,#-1
        blssu blssu_t
        brb blssu_t_x
    blssu_t: bisl2 #0x1000,r6
    blssu_t_x:
        cmpl #-1,#5
        blssu blssu_n
        brb blssu_n_x
    blssu_n: bisl2 #0x1000,r7
    blssu_n_x:
        cmpl #5,#-1
        bcs bcs_t
        brb bcs_t_x
    bcs_t: bisl2 #0x2000,r6
    bcs_t_x:
        cmpl #-1,#5
        bcs bcs_n
        brb bcs_n_x
    bcs_n: bisl2 #0x2000,r7
    bcs_n_x:
        addl3 #0x7FFFFFFF,#1,r1
        bvs bvs_t
        brb bvs_tx
    bvs_t: bisl2 #0x4000,r6
    bvs_tx:
        addl3 #2,#1,r1
        bvs bvs_n
        brb bvs_nx
    bvs_n: bisl2 #0x4000,r7
    bvs_nx:
        addl3 #2,#1,r1
        bvc bvc_t
        brb bvc_tx
    bvc_t: bisl2 #0x8000,r6
    bvc_tx:
        addl3 #0x7FFFFFFF,#1,r1
        bvc bvc_n
        brb bvc_nx
    bvc_n: bisl2 #0x8000,r7
    bvc_nx:
        movl r6,g_out
        movl r7,g_out+4
        ; BRB/BRW/BSBB/BSBW/JSB/JMP/RSB: each sets one bit
        clrl r6
        brb over1
        bisl2 #0x100,r6
    over1:
        brw over2
        bisl2 #0x200,r6
    over2:
        bsbb sub1
        bsbw sub2
        jsb sub4
        jmp done1
    sub1:
        bisl2 #1,r6
        rsb
    sub2:
        bisl2 #2,r6
        rsb
    sub4:
        bisl2 #4,r6
        rsb
    done1:
        movl r6,g_out+8
        ; ACBL counting up by 2 from 1 to 7: 1+3+5+7 = 16
        clrl r3
        movl #1,r2
    acb1:
        addl2 r2,r3
        acbl #7,#2,r2,acb1
        movl r3,g_out+12
        ; ACBW counting down from 10 to 1, summing
        clrl r3
        movw #10,r2
    acb2:
        cvtwl r2,r4
        addl2 r4,r3
        acbw #1,#-1,r2,acb2
        movl r3,g_out+16
        ; ACBB by 3 from 0 to 12: 0+3+6+9+12 = 30
        clrl r3
        clrb r2
    acb3:
        movzbl r2,r4
        addl2 r4,r3
        acbb #12,#3,r2,acb3
        movl r3,g_out+20
        ; AOBLSS: 0..9 (10 iterations); AOBLEQ: 0..10 (11 iterations)
        clrl r4
        clrl r3
    aob1:
        incl r4
        aoblss #10,r3,aob1
        movl r4,g_out+24
        clrl r4
        clrl r3
    aob2:
        incl r4
        aobleq #10,r3,aob2
        movl r4,g_out+28
        ; SOBGEQ from 5: 6 iterations; SOBGTR from 5: 5 iterations
        clrl r4
        movl #5,r3
    sob1:
        incl r4
        sobgeq r3,sob1
        movl r4,g_out+32
        clrl r4
        movl #5,r3
    sob2:
        incl r4
        sobgtr r3,sob2
        movl r4,g_out+36
        ; CASEL/CASEW/CASEB: selector minus base indexes a word displacement table
        movl #1,r1
        casel r1,#0,#2
    ct1:
        .word c0-ct1
        .word c1-ct1
        .word c2-ct1
        movl #203,g_out+40
        brb cdone1
    c0: movl #200,g_out+40
        brb cdone1
    c1: movl #201,g_out+40
        brb cdone1
    c2: movl #202,g_out+40
    cdone1:
        movw #12,r1
        casew r1,#10,#2
    ct2:
        .word d0-ct2
        .word d1-ct2
        .word d2-ct2
        movl #203,g_out+44
        brb cdone2
    d0: movl #200,g_out+44
        brb cdone2
    d1: movl #201,g_out+44
        brb cdone2
    d2: movl #202,g_out+44
    cdone2:
        movb #9,r1
        caseb r1,#0,#2
    ct3:
        .word e0-ct3
        .word e1-ct3
        .word e2-ct3
        movl #203,g_out+48
        brb cdone3
    e0: movl #200,g_out+48
        brb cdone3
    e1: movl #201,g_out+48
        brb cdone3
    e2: movl #202,g_out+48
    cdone3:
        movl #2,r1
        casel r1,#0,#2
    ct4:
        .word f0-ct4
        .word f0-ct4
        .word f2-ct4
        movl #203,g_out+52
        brb cdone4
    f0: movl #200,g_out+52
        brb cdone4
    f2: movl #202,g_out+52
    cdone4:
        ; jbr and every j<cc>: each taken one sets a bit
        clrl r6
        jbr j0
        bisl2 #0x8000,r6
    j0: cmpl #1,#2
        jneq j1
        bisl2 #0x8000,r6
    j1: bisl2 #1,r6
        cmpl #2,#2
        jeql j2
        bisl2 #0x8000,r6
    j2: bisl2 #2,r6
        cmpl #3,#2
        jgtr j3
        bisl2 #0x8000,r6
    j3: bisl2 #4,r6
        cmpl #2,#2
        jleq j4
        bisl2 #0x8000,r6
    j4: bisl2 #8,r6
        cmpl #2,#2
        jgeq j5
        bisl2 #0x8000,r6
    j5: bisl2 #16,r6
        cmpl #1,#2
        jlss j6
        bisl2 #0x8000,r6
    j6: bisl2 #32,r6
        cmpl #-1,#2
        jgtru j7
        bisl2 #0x8000,r6
    j7: bisl2 #64,r6
        cmpl #2,#-1
        jlequ j8
        bisl2 #0x8000,r6
    j8: bisl2 #128,r6
        cmpl #2,#2
        jgequ j9
        bisl2 #0x8000,r6
    j9: bisl2 #256,r6
        cmpl #2,#-1
        jlssu j10
        bisl2 #0x8000,r6
    j10: bisl2 #512,r6
        cmpl #2,#1
        jlss j11
        movl r6,g_out+56
        brb j12
    j11: movl #-1,g_out+56
    j12:
        ; a byte branch and a word branch across 200 bytes
        clrl r3
        brw far1
        .byte 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
    far1:
        incl r3
        brb far2
    far3:
        incl r3
        brw far4
    far2:
        brw far3
    far4:
        movl r3,g_out+60
    }
#endif
    for (i = 0; i < 16; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
