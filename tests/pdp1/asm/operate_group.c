// PDP-1 operate group (cla/cma/lat/lap/cli/clf/stf/nop/opr/hlt), alone and combined, run on
// open-simh's pdp1 with the test word switches at 012345. Each result is checked with sas; the
// block ends with `law 0456` and `hlt`, so AC = 0456 at the halt proves hlt stopped the machine
// before the C code's own return.
// SIMH: d tw 12345
// EXPECT_WORDS: 600012 777772 012345 017345 000036 777777 000000 700005 760200 640100
// EXPECT_WORDS: 760400 700005 761000 520004 760400 761200 520010 760400 707000 762200
// EXPECT_WORDS: 520005 760400 707000 762000 520006 760400 760300 520007 760400 220010
// EXPECT_WORDS: 764000 320011 200011 640100 760400 760000 760013 760015 760005 760017
// EXPECT_WORDS: 760001 700456 760400
// EXPECT_REG: AC 000456
// EXPECT_REG: PF 037
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp op_go
op_e1:  0777772
op_e2:  012345
op_e3:  017345
op_e4:  op_lp+1
op_e5:  0777777
op_t:   0
op_go:  law 5
        cla
        sza
        hlt
        law 5
        cma
        sas op_e1
        hlt
        cla cma
        sas op_e5
        hlt
        law 07000
        lat
        sas op_e2
        hlt
        law 07000
        opr 02000
        sas op_e3
        hlt
op_lp:  cla lap
        sas op_e4
        hlt
        lio op_e5
        cli
        dio op_t
        lac op_t
        sza
        hlt
        nop
        stf 3
        stf 5
        clf 5
        stf 7
        clf 1
        law 0456
        hlt
    }
#endif
    return r;
}
