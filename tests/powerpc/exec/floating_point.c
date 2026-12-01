// EXPECT: 511
// Floating-point execution, after mfmsr/mtmsr set MSR[FP]: double and single loads and stores,
// fadd/fsub/fmul/fdiv and their single forms, the multiply-add family, fabs/fnabs/fneg/fmr,
// frsp, fctiw (current rounding mode) vs fctiwz (toward zero), stfiwx, fcmpu, fsel, the
// fres/frsqrte estimates, and the FPSCR instructions mtfsfi/mtfsb1/mtfsb0/mffs/mcrfs.
// fd holds 1.5, 2.0 and -3.0 as doubles, 0.25 as a single, then scratch space.
int r;
unsigned int fd[16] = {0x3FF80000, 0, 0x40000000, 0, 0xC0080000, 0, 0x3E800000, 0};
int main() {
#if defined(__POWERPC__)
    asm {
        mfmsr r4
        ori r4,r4,0x2000
        mtmsr r4
        isync
        li r3,0
        lis r20,g_fd
        ori r20,r20,g_fd
        lfd f1,0(r20)
        lfd f2,8(r20)
        lfd f3,16(r20)
        fsub f0,f1,f1
        fadd f4,f1,f2
        fctiwz f5,f4
        stfd f5,32(r20)
        lwz r5,36(r20)
        fctiw f6,f4
        stfd f6,32(r20)
        lwz r6,36(r20)
        cmpwi r5,3
        bne fp_1
        cmpwi r6,4
        bne fp_1
        ori r3,r3,1
    fp_1:
        fdiv f4,f3,f2
        fctiwz f5,f4
        stfd f5,32(r20)
        lwz r5,36(r20)
        fsub f4,f1,f2
        fabs f6,f4
        fnabs f7,f6
        fneg f8,f7
        fmr f9,f8
        fmul f9,f9,f2
        fmul f9,f9,f2
        fmul f9,f9,f2
        fctiwz f9,f9
        stfd f9,32(r20)
        lwz r6,36(r20)
        cmpwi r5,-1
        bne fp_2
        cmpwi r6,4
        bne fp_2
        ori r3,r3,2
    fp_2:
        fmadd f4,f1,f2,f3
        fcmpu cr1,f4,f0
        bne cr1,fp_3
        fnmsub f5,f1,f2,f3
        fctiwz f5,f5
        stfd f5,32(r20)
        lwz r5,36(r20)
        cmpwi r5,-6
        bne fp_3
        fmsub f6,f1,f2,f2
        fnmadd f7,f1,f2,f2
        fadd f8,f6,f7
        fcmpo cr2,f8,f3
        bge cr2,fp_3
        ori r3,r3,4
    fp_3:
        lfs f10,24(r20)
        fadds f11,f10,f10
        fmuls f11,f11,f2
        stfs f11,40(r20)
        lwz r5,40(r20)
        frsp f12,f1
        stfs f12,44(r20)
        lwz r6,44(r20)
        lis r7,0x3F80
        cmpw r5,r7
        bne fp_4
        lis r7,0x3FC0
        cmpw r6,r7
        bne fp_4
        ori r3,r3,8
    fp_4:
        fsel f4,f3,f1,f2
        fsel f5,f2,f1,f3
        fsub f6,f4,f2
        fsub f7,f5,f1
        fadd f6,f6,f7
        fcmpu cr0,f6,f0
        bne fp_5
        ori r3,r3,16
    fp_5:
        fmul f4,f1,f2
        fctiwz f4,f4
        li r5,48
        stfiwx f4,r20,r5
        lwz r6,48(r20)
        cmpwi r6,3
        bne fp_6
        ori r3,r3,32
    fp_6:
        fadd f4,f1,f2
        mtfsfi cr7,1
        fctiw f5,f4
        stfd f5,32(r20)
        lwz r5,32+4(r20)
        mtfsfi cr7,0
        mtfsb1 31
        fctiw f6,f4
        stfd f6,32(r20)
        lwz r6,36(r20)
        mtfsb0 31
        mffs f7
        stfd f7,32(r20)
        lwz r7,36(r20)
        cmpwi r5,3
        bne fp_7
        cmpwi r6,3
        bne fp_7
        andi. r7,r7,3
        bne fp_7
        ori r3,r3,64
    fp_7:
        mtfsfi cr7,3
        mcrfs cr2,cr7
        mtfsfi cr7,0
        bf 10,fp_8
        bf 11,fp_8
        ori r3,r3,128
    fp_8:
        fres f4,f2
        frsqrte f5,f2
        fmul f4,f4,f2
        fmul f5,f5,f5
        fmul f5,f5,f2
        lis r5,0x4090
        stw r5,32(r20)
        li r5,0
        stw r5,36(r20)
        lfd f6,32(r20)
        fmul f4,f4,f6
        fmul f5,f5,f6
        fctiw f4,f4
        fctiw f5,f5
        stfd f4,32(r20)
        lwz r5,36(r20)
        stfd f5,32(r20)
        lwz r6,36(r20)
        cmpwi r5,900
        blt fp_9
        cmpwi r5,1150
        bgt fp_9
        cmpwi r6,900
        blt fp_9
        cmpwi r6,1150
        bgt fp_9
        fdivs f7,f2,f2
        fsubs f7,f7,f7
        fcmpu cr0,f7,f0
        bne fp_9
        ori r3,r3,256
    fp_9:
        lis r5,g_r
        ori r5,r5,g_r
        stw r3,0(r5)
    }
#endif
    return r;
}
