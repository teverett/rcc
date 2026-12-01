// EXPECT: 255
// Special-purpose and supervisor registers: mtspr/mfspr through SPRG0/SPRG1, the numbered forms of
// LR/CTR/XER and the PVR (a 750: version 8), segment registers through mtsr/mfsr and
// mtsrin/mfsrin, rfi returning through SRR0/SRR1, non-trapping tw/twi forms, and the cache, TLB
// and synchronization instructions executing without faulting. (mftb/mftbu are checked by
// encoding only: qemu's bare `-M none` machine has no time base and crashes reading it.)
int r;
int scratch[16];
int main() {
#if defined(__POWERPC__)
    asm {
        li r3,0
        lis r4,0x1234
        ori r4,r4,0x5678
        mtspr 272,r4
        li r5,-7
        mtspr 273,r5
        mfspr r6,272
        mfspr r7,273
        cmpw r6,r4
        bne sr_1
        cmpwi r7,-7
        bne sr_1
        ori r3,r3,1
    sr_1:
        li r4,42
        mtspr 8,r4
        mflr r5
        li r4,43
        mtctr r4
        mfspr r6,9
        li r4,0
        mtspr 1,r4
        mfxer r7
        cmpwi r5,42
        bne sr_2
        cmpwi r6,43
        bne sr_2
        cmpwi r7,0
        bne sr_2
        ori r3,r3,2
    sr_2:
        mfsr r20,15
        lis r4,0x0012
        ori r4,r4,0x3456
        mtsr 15,r4
        isync
        mfsr r5,15
        lis r6,0xF000
        mfsrin r7,r6
        mtsr 15,r20
        isync
        cmpw r5,r4
        bne sr_3
        cmpw r7,r4
        bne sr_3
        ori r3,r3,4
    sr_3:
        mfsr r20,14
        lis r6,0xE000
        lis r4,0x0034
        mtsrin r4,r6
        isync
        mfsr r5,14
        mtsr 14,r20
        isync
        cmpw r5,r4
        bne sr_4
        ori r3,r3,8
    sr_4:
        mfspr r4,287
        srwi r4,r4,16
        cmpwi r4,8
        bne sr_5
        ori r3,r3,16
    sr_5:
        lis r4,sr_target
        ori r4,r4,sr_target
        mtspr 26,r4
        mfmsr r5
        mtspr 27,r5
        rfi
        b sr_6
    sr_target:
        ori r3,r3,32
    sr_6:
        li r4,1
        li r5,2
        tweq r4,r5
        twgti r4,5
        tw 4,r4,r5
        twi 16,r5,0
        twllt r5,r4
        ori r3,r3,64
        lis r20,g_scratch
        ori r20,r20,g_scratch
        li r21,0
        dcbt r21,r20
        dcbtst r21,r20
        dcbf r21,r20
        dcbst r21,r20
        icbi r21,r20
        dcbi r21,r20
        sync
        eieio
        isync
        tlbie r20
        tlbsync
        sync
        ori r3,r3,128
        lis r5,g_r
        ori r5,r5,g_r
        stw r3,0(r5)
    }
#endif
    return r;
}
