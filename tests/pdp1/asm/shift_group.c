// PDP-1 shift group: every rotate (ral/rar/ril/rir/rcl/rcr) and shift (sal/sar/sil/sir/scl/scr)
// with counts from 1 to 9, plus a raw sft word, run on open-simh's pdp1. Each result is checked
// with sas against the value the handbook's rules give (rotates are cyclic; shifts keep the sign
// bit and fill with copies of it; the combined forms treat IO as an 18-bit extension of AC); a
// mismatch halts with the wrong value in AC.
// EXPECT_WORDS: 600026 000005 000040 000000 000010 010000 040000 020000 777775 777773
// EXPECT_WORDS: 000012 400002 400005 700001 000200 400000 000001 200000 000004 700001
// EXPECT_WORDS: 661007 520007 760400 671777 520010 760400 665003 520011 760400 675001
// EXPECT_WORDS: 520012 760400 710004 675001 520013 760400 665001 520014 760400 220004
// EXPECT_WORDS: 662001 320006 200006 520015 760400 672003 320006 200006 520016 760400
// EXPECT_WORDS: 666001 320006 200006 520017 760400 676003 320006 200006 520020 760400
// EXPECT_WORDS: 760200 220005 663003 320006 200006 520021 760400 700001 764000 673001
// EXPECT_WORDS: 640100 760400 320006 200006 520022 760400 760200 667001 520023 760400
// EXPECT_WORDS: 677003 640100 760400 320006 200006 520024 760400 700001 661003 520025
// EXPECT_WORDS: 760400 700777
// EXPECT_REG: AC 000777
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp sh_go
sh_5:   5
sh_40:  040
sh_t:   0
sh_e1:  010
sh_e2:  010000
sh_e3:  040000
sh_e4:  020000
sh_e5:  0777775
sh_e6:  0777773
sh_e7:  012
sh_e8:  0400002
sh_e9:  0400005
sh_e10: 0700001
sh_e11: 0200
sh_e12: 0400000
sh_e13: 1
sh_e14: 0200000
sh_e15: 4
sh_go:  law 1
        ral 3
        sas sh_e1
        hlt
        rar 9
        sas sh_e2
        hlt
        sal 2
        sas sh_e3
        hlt
        sar 1
        sas sh_e4
        hlt
        law i 4
        sar 1
        sas sh_e5
        hlt
        sal 1
        sas sh_e6
        hlt
        lio sh_5
        ril 1
        dio sh_t
        lac sh_t
        sas sh_e7
        hlt
        rir 2
        dio sh_t
        lac sh_t
        sas sh_e8
        hlt
        sil 1
        dio sh_t
        lac sh_t
        sas sh_e9
        hlt
        sir 2
        dio sh_t
        lac sh_t
        sas sh_e10
        hlt
        cla
        lio sh_40
        rcl 2
        dio sh_t
        lac sh_t
        sas sh_e11
        hlt
        law 1
        cli
        rcr 1
        sza
        hlt
        dio sh_t
        lac sh_t
        sas sh_e12
        hlt
        cla
        scl 1
        sas sh_e13
        hlt
        scr 2
        sza
        hlt
        dio sh_t
        lac sh_t
        sas sh_e14
        hlt
        law 1
        sft 01003
        sas sh_e15
        hlt
        law 0777
        dac G_r
    }
#endif
    return r;
}
