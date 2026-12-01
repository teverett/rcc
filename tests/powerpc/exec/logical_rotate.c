// EXPECT: 511
// Logical, shift and rotate semantics: andc/eqv/nand/orc/nor, andi./andis. recording CR0,
// oris/xoris, cntlzw, extsb/extsh, slw/srw with counts of 32 or more, sraw/srawi setting XER[CA]
// only for a negative value losing one bits, rlwinm/rlwimi/rlwnm and the simplified forms.
int r;
int main() {
#if defined(__POWERPC__)
    asm {
        li r3,0
        li r4,0x0F0F
        li r5,0x00FF
        andc r6,r4,r5
        eqv r7,r4,r5
        nand r8,r4,r5
        orc r9,r4,r5
        nor r10,r4,r5
        cmpwi r6,0x0F00
        bne lr_1
        lis r11,0xFFFF
        ori r11,r11,0xF00F
        cmpw r7,r11
        bne lr_1
        lis r11,0xFFFF
        ori r11,r11,0xFFF0
        cmpw r8,r11
        bne lr_1
        lis r11,0xFFFF
        ori r11,r11,0xFF0F
        cmpw r9,r11
        bne lr_1
        lis r11,0xFFFF
        ori r11,r11,0xF000
        cmpw r10,r11
        bne lr_1
        ori r3,r3,1
    lr_1:
        li r4,0x00F0
        andi. r6,r4,0x000F
        bne lr_2
        lis r4,0x1200
        andis. r6,r4,0x0200
        beq lr_2
        oris r7,r4,0x0034
        xoris r7,r7,0x1000
        lis r8,0x0234
        cmpw r7,r8
        bne lr_2
        ori r3,r3,2
    lr_2:
        li r4,1
        cntlzw r6,r4
        li r4,0
        cntlzw r7,r4
        cmpwi r6,31
        bne lr_3
        cmpwi r7,32
        bne lr_3
        ori r3,r3,4
    lr_3:
        li r4,0x0080
        extsb r6,r4
        lis r5,1
        ori r5,r5,0x8001
        extsh r7,r5
        cmpwi r6,-128
        bne lr_4
        cmpwi r7,-32767
        bne lr_4
        ori r3,r3,8
    lr_4:
        li r4,-1
        li r5,32
        slw r6,r4,r5
        srw r7,r4,r5
        li r5,4
        srw r8,r4,r5
        cmpwi r6,0
        bne lr_5
        cmpwi r7,0
        bne lr_5
        lis r9,0x0FFF
        ori r9,r9,0xFFFF
        cmpw r8,r9
        bne lr_5
        ori r3,r3,16
    lr_5:
        li r4,-5
        srawi r6,r4,1
        mfxer r7
        li r4,-4
        srawi r8,r4,1
        mfxer r9
        li r5,40
        sraw r10,r4,r5
        cmpwi r6,-3
        bne lr_6
        andis. r7,r7,0x2000
        beq lr_6
        cmpwi r8,-2
        bne lr_6
        andis. r9,r9,0x2000
        bne lr_6
        cmpwi r10,-1
        bne lr_6
        ori r3,r3,32
    lr_6:
        lis r4,0x1234
        ori r4,r4,0x5678
        rlwinm r6,r4,8,24,31
        rotlwi r7,r4,16
        lis r8,0x5678
        ori r8,r8,0x1234
        cmpwi r6,0x12
        bne lr_7
        cmpw r7,r8
        bne lr_7
        ori r3,r3,64
    lr_7:
        lis r4,0x1234
        ori r4,r4,0x5678
        li r6,0
        rlwimi r6,r4,0,16,23
        li r5,4
        rlwnm r7,r4,r5,28,31
        extrwi r8,r4,4,8
        cmpwi r6,0x5600
        bne lr_8
        cmpwi r7,1
        bne lr_8
        cmpwi r8,3
        bne lr_8
        ori r3,r3,128
    lr_8:
        li r4,-1
        clrlwi r6,r4,24
        clrrwi r7,r4,4
        li r8,0
        li r9,0x5
        insrwi r8,r9,4,28
        slwi r10,r9,3
        cmpwi r6,255
        bne lr_9
        cmpwi r7,-16
        bne lr_9
        cmpwi r8,5
        bne lr_9
        cmpwi r10,40
        bne lr_9
        ori r3,r3,256
    lr_9:
        lis r5,g_r
        ori r5,r5,g_r
        stw r3,0(r5)
    }
#endif
    return r;
}
