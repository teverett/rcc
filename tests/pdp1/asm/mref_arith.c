// PDP-1 arithmetic memory-reference instructions (add/sub/idx/isp), direct and indirect, run on
// open-simh's pdp1. Values are one's complement: 0777775 is -2, 0777774 is -3. isp skips when the
// incremented value is positive (including the +0 that -1 + 1 gives).
// EXPECT_WORDS: 600014 000005 000003 777775 777774 000004 000005 000006 000000 200004
// EXPECT_WORDS: 400005 430011 410010 240013 440013 450012 460006 760400 470012 760400
// EXPECT_WORDS: 460007 600032 760400 200013 400006 420007
// EXPECT_REG: AC 000016
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp ar_go
ar_a:   5
ar_b:   3
ar_n:   0777775
ar_m:   0777774
ar_pa:  ar_a
ar_pb:  ar_b
ar_pn:  ar_n
ar_s:   0
ar_go:  lac ar_a
        add ar_b
        sub i ar_pb
        add i ar_pa
        dac ar_s
        idx ar_s
        idx i ar_pn
        isp ar_n
        hlt
        isp i ar_pn
        hlt
        isp ar_m
        jmp ar_k
        hlt
ar_k:   lac ar_s
        add ar_n
        sub ar_m
        dac G_r
    }
#endif
    return r;
}
