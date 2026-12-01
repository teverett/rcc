// PDP-10 instructions open-simh's KS10 can't run on the KL10's terms, checked by their
// words only (the block jumps over them): TOPS-10/TOPS-20 MUUOs, the KA10/KI10/TOPS-10
// KL10 long-mode floating point, UFA, DFN, G floating, XBLT, MAP, JEN, XJEN, XPCW, the
// remaining EXTEND words, and KL10 in-out instructions.
// EXPECT_WORDS: 040100000100 041100000100 047100000100 050100000100 051100000100 055100000100 056100000100 057100000100 060100000100 061100000100 062100000100 062100000100 063100000100 064100000100 065100000100 066100000100 067100000100 070100000100 071100000100 072100000100 073100000100 074100000100 075100000100 076100000100 077100000100 100100000100 104100000100 130144000200 131144000200 141144000200 151144000200 161144000200 171144000200 102144000200 103144000200 106144000200 107144000200 257144000200 001000000300 002000000300 003000000300 004000000300 005000000300 006000000300 007000000300 010000000300 011000000300 012000000300 013000000300 014000000300 015000000300 017000000300 020000000300 021000000300 022000000300 023000000300 024000000300 025000000300 026000000300 027000000300 030000000300 031000000300 254520000400 254320000400 254360000400 700020000400 700120000400 700420000400 700520000400 701120000400 701460000400 701520000400 701560000400 701660000400 701720000400 701760000400 702020000400 702060000400 702120000400 702420000400 702460000400 700000000500 700400000500 701000000500 701400000500 702000000500 702400000500 717400000500 700040000500 700440000500 701040000500 701440000500 702040000500 702440000500 717440000500 700100000500 700500000500 701100000500 701500000500 702100000500 702500000500 717500000500 700140000500 700540000500 701140000500 701540000500 702140000500 702540000500 717540000500 700200000500 700600000500 701200000500 701600000500 702200000500 702600000500 717600000500 700240000500 700640000500 701240000500 701640000500 702240000500 702640000500 717640000500 700300000500 700700000500 701300000500 701700000500 702300000500 702700000500 717700000500 700340000500 700740000500 701340000500 701740000500 702340000500 702740000500 717740000500
// EXPECT_AC: AC1 000000000000
unsigned in[1] = {05};
unsigned out[1];
unsigned want[1] = {05};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        jrst eo_end
        call 2,0100
        init 2,0100
        calli 2,0100
        open 2,0100
        ttcall 2,0100
        rename 2,0100
        in 2,0100
        out 2,0100
        setsts 2,0100
        stato 2,0100
        status 2,0100
        getsts 2,0100
        statz 2,0100
        inbuf 2,0100
        outbuf 2,0100
        input 2,0100
        output 2,0100
        close 2,0100
        releas 2,0100
        mtape 2,0100
        ugetf 2,0100
        useti 2,0100
        useto 2,0100
        lookup 2,0100
        enter 2,0100
        ujen 2,0100
        jsys 2,0100
        ufa 3,0200(4)
        dfn 3,0200(4)
        fadl 3,0200(4)
        fsbl 3,0200(4)
        fmpl 3,0200(4)
        fdvl 3,0200(4)
        gfad 3,0200(4)
        gfsb 3,0200(4)
        gfmp 3,0200(4)
        gfdv 3,0200(4)
        map 3,0200(4)
        cmpsl 0300
        cmpse 0300
        cmpsle 0300
        edit 0300
        cmpsge 0300
        cmpsn 0300
        cmpsg 0300
        cvtdbo 0300
        cvtdbt 0300
        cvtbdo 0300
        cvtbdt 0300
        movso 0300
        movst 0300
        movsrj 0300
        xblt 0300
        gsngl 0300
        gdble 0300
        gdfix 0300
        gfix 0300
        gdfixr 0300
        gfixr 0300
        dgfltr 0300
        gfltr 0300
        gfsc 0300
        jen i 0400
        xjen i 0400
        xpcw i 0400
        aprid i 0400
        wrfil i 0400
        rdera i 0400
        sbdiag i 0400
        clrpt i 0400
        swpia i 0400
        swpva i 0400
        swpua i 0400
        swpio i 0400
        swpvo i 0400
        swpuo i 0400
        rdperf i 0400
        rdtime i 0400
        wrpae i 0400
        rdmact i 0400
        rdeact i 0400
        blki apr,0500
        blki pi,0500
        blki pag,0500
        blki cca,0500
        blki tim,0500
        blki mtr,0500
        blki 0174,0500
        datai apr,0500
        datai pi,0500
        datai pag,0500
        datai cca,0500
        datai tim,0500
        datai mtr,0500
        datai 0174,0500
        blko apr,0500
        blko pi,0500
        blko pag,0500
        blko cca,0500
        blko tim,0500
        blko mtr,0500
        blko 0174,0500
        datao apr,0500
        datao pi,0500
        datao pag,0500
        datao cca,0500
        datao tim,0500
        datao mtr,0500
        datao 0174,0500
        cono apr,0500
        cono pi,0500
        cono pag,0500
        cono cca,0500
        cono tim,0500
        cono mtr,0500
        cono 0174,0500
        coni apr,0500
        coni pi,0500
        coni pag,0500
        coni cca,0500
        coni tim,0500
        coni mtr,0500
        coni 0174,0500
        consz apr,0500
        consz pi,0500
        consz pag,0500
        consz cca,0500
        consz tim,0500
        consz mtr,0500
        consz 0174,0500
        conso apr,0500
        conso pi,0500
        conso pag,0500
        conso cca,0500
        conso tim,0500
        conso mtr,0500
        conso 0174,0500
eo_end:
        move 01,g_in+0
        movem 01,g_out+0
    }
#endif
    for (i = 0; i < 1; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
