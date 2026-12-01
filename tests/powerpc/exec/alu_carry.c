// EXPECT: 255
// Carrying and extended arithmetic through XER[CA] (addc/adde/addze/addme/addic/subfc/subfe/
// subfic/subfze/subfme), the multiply and divide family, and overflow recording through XER[SO,OV]
// (addo., mfxer, mcrxr, bso/bt).
int r;
int main() {
#if defined(__POWERPC__)
    asm {
        li r3,0
        li r4,-1
        li r5,1
        addc r6,r4,r5
        li r7,0
        adde r8,r7,r7
        cmpwi r6,0
        bne ac_1
        cmpwi r8,1
        bne ac_1
        ori r3,r3,1
    ac_1:
        li r4,1
        li r5,2
        subfc r6,r5,r4
        li r7,0
        subfe r8,r7,r7
        cmpwi r6,-1
        bne ac_2
        cmpwi r8,-1
        bne ac_2
        ori r3,r3,2
    ac_2:
        li r4,-1
        li r7,5
        addic r6,r4,1
        addze r8,r7
        addic r6,r4,1
        addme r9,r7
        cmpwi r8,6
        bne ac_3
        cmpwi r9,5
        bne ac_3
        ori r3,r3,4
    ac_3:
        li r4,3
        li r7,5
        subfic r6,r4,10
        subfze r8,r7
        subfme r9,r7
        cmpwi r6,7
        bne ac_4
        cmpwi r8,-5
        bne ac_4
        cmpwi r9,-7
        bne ac_4
        ori r3,r3,8
    ac_4:
        li r4,-2
        li r5,3
        mullw r6,r4,r5
        mulhw r8,r4,r5
        mulhwu r9,r4,r5
        cmpwi r6,-6
        bne ac_5
        cmpwi r8,-1
        bne ac_5
        cmpwi r9,2
        bne ac_5
        ori r3,r3,16
    ac_5:
        li r4,-7
        li r5,2
        divw r6,r4,r5
        divwu r8,r4,r5
        lis r9,0x7FFF
        ori r9,r9,0xFFFC
        cmpwi r6,-3
        bne ac_6
        cmpw cr7,r8,r9
        bne cr7,ac_6
        ori r3,r3,32
    ac_6:
        li r7,0
        mtxer r7
        lis r4,0x7FFF
        ori r4,r4,0xFFFF
        li r5,1
        addo. r6,r4,r5
        bns ac_7
        mfxer r7
        andis. r8,r7,0xC000
        lis r9,0xC000
        cmpw r8,r9
        bne ac_7
        mcrxr cr1
        bf 5,ac_7
        mfxer r7
        andis. r8,r7,0xC000
        bne ac_7
        ori r3,r3,64
    ac_7:
        li r4,7
        mulli r6,r4,-3
        neg r8,r6
        cmpwi r6,-21
        bne ac_8
        cmpwi r8,21
        bne ac_8
        ori r3,r3,128
    ac_8:
        lis r5,g_r
        ori r5,r5,g_r
        stw r3,0(r5)
    }
#endif
    return r;
}
