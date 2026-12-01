// EXPECT: 1023
// Branch and condition-register semantics: compares into fields other than cr0, signed vs
// unsigned compares, bdnz counting through CTR, bt/bf on CR bits, bc with explicit BO/BI, bl/blr
// and mtctr/bctrl round trips through LR and CTR, the CR logical instructions, mcrf, mfcr/mtcrf,
// and record forms setting CR0 from the result's sign.
int r;
int main() {
#if defined(__POWERPC__)
    asm {
        li r3,0
        li r4,-1
        li r5,1
        cmpw cr3,r4,r5
        cmplw cr5,r4,r5
        bge cr3,bc_1
        ble cr5,bc_1
        ori r3,r3,1
    bc_1:
        li r4,10
        mtctr r4
        li r6,0
    bc_loop:
        addi r6,r6,3
        bdnz bc_loop
        mfctr r7
        cmpwi r6,30
        bne bc_2
        cmpwi r7,0
        bne bc_2
        ori r3,r3,2
    bc_2:
        li r4,7
        cmpwi cr2,r4,7
        bf 10,bc_3
        bt 8,bc_3
        bc 12,10,bc_2ok
        b bc_3
    bc_2ok:
        bc 4,10,bc_3
        ori r3,r3,4
    bc_3:
        bl bc_sub
        cmpwi r6,99
        bne bc_4
        ori r3,r3,8
        b bc_4
    bc_sub:
        li r6,99
        blr
    bc_4:
        lis r4,bc_sub2
        ori r4,r4,bc_sub2
        mtctr r4
        bctrl
        cmpwi r6,77
        bne bc_5
        ori r3,r3,16
        b bc_5
    bc_sub2:
        li r6,77
        mflr r8
        mtlr r8
        blr
    bc_5:
        crset 4
        crclr 5
        crand 6,4,5
        cror 7,4,5
        crxor 8,4,4
        crnot 9,8
        creqv 10,4,5
        crnand 11,4,4
        mfcr r6
        rlwinm r6,r6,12,24,31
        cmpwi r6,0x94
        bne bc_6
        ori r3,r3,32
    bc_6:
        li r4,5
        cmpwi cr0,r4,5
        mcrf cr6,cr0
        bne cr6,bc_7
        lis r4,0x8000
        mtcrf 0x80,r4
        bge cr0,bc_7
        ori r3,r3,64
    bc_7:
        li r4,3
        li r5,5
        subf. r6,r5,r4
        bge bc_8
        add. r6,r4,r5
        ble bc_8
        li r7,0
        and. r6,r7,r4
        bne bc_8
        ori r3,r3,128
    bc_8:
        li r4,3
        mtctr r4
        li r6,0
    bc_loop2:
        addi r6,r6,1
        cmpwi r6,100
        bdnzf 2,bc_loop2
        cmpwi r6,3
        bne bc_9
        ori r3,r3,256
    bc_9:
        lis r4,bc_10
        ori r4,r4,bc_10
        mtctr r4
        li r5,1
        cmpwi r5,1
        beqctr
        b bc_10b
    bc_10:
        ori r3,r3,512
    bc_10b:
        lis r5,g_r
        ori r5,r5,g_r
        stw r3,0(r5)
    }
#endif
    return r;
}
