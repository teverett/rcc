// EXPECT: 511
// Load/store semantics on big-endian memory: byte/halfword zero- and sign-extension, update forms
// writing the effective address back to rA, indexed forms, byte-reversed loads and stores,
// lmw/stmw (r29-r31: r31 is the frame pointer, stored and reloaded unchanged), the string
// instructions (lswi/stswi, and lswx counted by XER), the lwarx/stwcx. reservation pair, and dcbz
// clearing a whole 32-byte cache block.
int r;
int buf[32];
int main() {
#if defined(__POWERPC__)
    asm {
        li r3,0
        lis r20,g_buf
        ori r20,r20,g_buf
        lis r4,0x80FF
        ori r4,r4,0x1234
        stw r4,0(r20)
        lbz r5,0(r20)
        lha r6,0(r20)
        lhz r7,2(r20)
        cmpwi r5,0x80
        bne ls_1
        cmpwi r6,-32513
        bne ls_1
        cmpwi r7,0x1234
        bne ls_1
        ori r3,r3,1
    ls_1:
        mr r21,r20
        li r4,77
        stwu r4,8(r21)
        lwzu r5,-8(r21)
        subf r6,r20,r21
        lwz r7,8(r20)
        cmpwi r6,0
        bne ls_2
        cmpwi r7,77
        bne ls_2
        lwz r8,0(r21)
        lis r9,0x80FF
        ori r9,r9,0x1234
        cmpw r8,r9
        bne ls_2
        ori r3,r3,2
    ls_2:
        li r4,12
        li r5,-3
        sthx r5,r20,r4
        lhax r6,r20,r4
        lhzx r7,r20,r4
        li r8,0x5A
        stbx r8,r20,r4
        lbzx r9,r20,r4
        cmpwi r6,-3
        bne ls_3
        cmplwi r7,0xFFFD
        bne ls_3
        cmpwi r9,0x5A
        bne ls_3
        ori r3,r3,4
    ls_3:
        lis r4,0x1122
        ori r4,r4,0x3344
        li r5,16
        stwbrx r4,r20,r5
        lwz r6,16(r20)
        lwbrx r7,r20,r5
        lhbrx r8,r20,r5
        lis r9,0x4433
        ori r9,r9,0x2211
        cmpw r6,r9
        bne ls_4
        cmpw r7,r4
        bne ls_4
        cmpwi r8,0x3344
        bne ls_4
        li r10,0x1234
        sthbrx r10,r20,r5
        lhz r11,16(r20)
        cmpwi r11,0x3412
        bne ls_4
        ori r3,r3,8
    ls_4:
        li r29,29
        li r30,30
        addi r21,r20,32
        stmw r29,0(r21)
        li r29,0
        li r30,0
        lwz r22,4(r21)
        lmw r29,0(r21)
        add r23,r29,r30
        cmpwi r22,30
        bne ls_5
        cmpwi r23,59
        bne ls_5
        ori r3,r3,16
    ls_5:
        lis r4,0x4142
        ori r4,r4,0x4344
        li r5,0x4546
        addi r21,r20,48
        stw r4,0(r21)
        sth r5,4(r21)
        lswi r10,r21,6
        lis r9,0x4546
        cmpw r10,r4
        bne ls_6
        cmpw r11,r9
        bne ls_6
        addi r22,r20,56
        stswi r10,r22,5
        lbz r12,4(r22)
        cmpwi r12,0x45
        bne ls_6
        li r12,3
        mtxer r12
        li r13,0
        lswx r14,r21,r13
        lis r9,0x4142
        ori r9,r9,0x4300
        cmpw r14,r9
        bne ls_6
        ori r3,r3,32
    ls_6:
        addi r21,r20,64
        li r4,500
        stw r4,0(r21)
        li r5,0
        lwarx r6,r5,r21
        addi r6,r6,1
        stwcx. r6,r5,r21
        bne ls_7
        lwz r7,0(r21)
        cmpwi r7,501
        bne ls_7
        ori r3,r3,64
    ls_7:
        addi r21,r20,64
        clrrwi r21,r21,5
        li r4,-1
        stw r4,0(r21)
        stw r4,28(r21)
        li r5,0
        dcbz r5,r21
        dcbst r5,r21
        sync
        lwz r6,0(r21)
        lwz r7,28(r21)
        or. r6,r6,r7
        bne ls_8
        ori r3,r3,128
    ls_8:
        addi r21,r20,100
        li r4,9
        li r5,4
        stwux r4,r21,r5
        subf r6,r20,r21
        lwz r7,104(r20)
        cmpwi r6,104
        bne ls_9
        cmpwi r7,9
        bne ls_9
        ori r3,r3,256
    ls_9:
        lis r5,g_r
        ori r5,r5,g_r
        stw r3,0(r5)
    }
#endif
    return r;
}
