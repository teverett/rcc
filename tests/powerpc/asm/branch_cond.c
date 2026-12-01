// bc/bclr/bcctr and every simplified conditional, CTR-decrementing and CR-bit branch.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x41820004 0x409F0000 0x42800009 0x60000000 0x41800102 0x42007FFF 0x4E800020 0x4D9E0020
// EXPECT_WORDS: 0x4E800021 0x4D9E0021 0x4E800420 0x4D9E0420 0x4E800421 0x4D9E0421 0x4E800020 0x4E800021
// EXPECT_WORDS: 0x4E800420 0x4E800421 0x41800004 0x60000000 0x419CFFFC 0x41840005 0x41800042 0x41880043
// EXPECT_WORDS: 0x4D800020 0x4D8C0020 0x4D800021 0x4D8C0021 0x4D800420 0x4D8C0420 0x4D800421 0x4D8C0421
// EXPECT_WORDS: 0x40810004 0x60000000 0x409DFFFC 0x40850005 0x40810042 0x40890043 0x4C810020 0x4C8D0020
// EXPECT_WORDS: 0x4C810021 0x4C8D0021 0x4C810420 0x4C8D0420 0x4C810421 0x4C8D0421 0x41820004 0x60000000
// EXPECT_WORDS: 0x419EFFFC 0x41860005 0x41820042 0x418A0043 0x4D820020 0x4D8E0020 0x4D820021 0x4D8E0021
// EXPECT_WORDS: 0x4D820420 0x4D8E0420 0x4D820421 0x4D8E0421 0x40800004 0x60000000 0x409CFFFC 0x40840005
// EXPECT_WORDS: 0x40800042 0x40880043 0x4C800020 0x4C8C0020 0x4C800021 0x4C8C0021 0x4C800420 0x4C8C0420
// EXPECT_WORDS: 0x4C800421 0x4C8C0421 0x41810004 0x60000000 0x419DFFFC 0x41850005 0x41810042 0x41890043
// EXPECT_WORDS: 0x4D810020 0x4D8D0020 0x4D810021 0x4D8D0021 0x4D810420 0x4D8D0420 0x4D810421 0x4D8D0421
// EXPECT_WORDS: 0x40800004 0x60000000 0x409CFFFC 0x40840005 0x40800042 0x40880043 0x4C800020 0x4C8C0020
// EXPECT_WORDS: 0x4C800021 0x4C8C0021 0x4C800420 0x4C8C0420 0x4C800421 0x4C8C0421 0x40820004 0x60000000
// EXPECT_WORDS: 0x409EFFFC 0x40860005 0x40820042 0x408A0043 0x4C820020 0x4C8E0020 0x4C820021 0x4C8E0021
// EXPECT_WORDS: 0x4C820420 0x4C8E0420 0x4C820421 0x4C8E0421 0x40810004 0x60000000 0x409DFFFC 0x40850005
// EXPECT_WORDS: 0x40810042 0x40890043 0x4C810020 0x4C8D0020 0x4C810021 0x4C8D0021 0x4C810420 0x4C8D0420
// EXPECT_WORDS: 0x4C810421 0x4C8D0421 0x41830004 0x60000000 0x419FFFFC 0x41870005 0x41830042 0x418B0043
// EXPECT_WORDS: 0x4D830020 0x4D8F0020 0x4D830021 0x4D8F0021 0x4D830420 0x4D8F0420 0x4D830421 0x4D8F0421
// EXPECT_WORDS: 0x40830004 0x60000000 0x409FFFFC 0x40870005 0x40830042 0x408B0043 0x4C830020 0x4C8F0020
// EXPECT_WORDS: 0x4C830021 0x4C8F0021 0x4C830420 0x4C8F0420 0x4C830421 0x4C8F0421 0x41830004 0x60000000
// EXPECT_WORDS: 0x419FFFFC 0x41870005 0x41830042 0x418B0043 0x4D830020 0x4D8F0020 0x4D830021 0x4D8F0021
// EXPECT_WORDS: 0x4D830420 0x4D8F0420 0x4D830421 0x4D8F0421 0x40830004 0x60000000 0x409FFFFC 0x40870005
// EXPECT_WORDS: 0x40830042 0x408B0043 0x4C830020 0x4C8F0020 0x4C830021 0x4C8F0021 0x4C830420 0x4C8F0420
// EXPECT_WORDS: 0x4C830421 0x4C8F0421 0x42000000 0x42000005 0x42000082 0x42000083 0x4E000020 0x4E000021
// EXPECT_WORDS: 0x42400000 0x42400005 0x42400082 0x42400083 0x4E400020 0x4E400021 0x41860004 0x419F0001
// EXPECT_WORDS: 0x41820082 0x41820083 0x4D820020 0x4D9E0021 0x40860004 0x409F0001 0x40820082 0x40820083
// EXPECT_WORDS: 0x4C820020 0x4C9E0021 0x41060004 0x411F0001 0x41020082 0x41020083 0x4D020020 0x4D1E0021
// EXPECT_WORDS: 0x40060004 0x401F0001 0x40020082 0x40020083 0x4C020020 0x4C1E0021 0x41460004 0x415F0001
// EXPECT_WORDS: 0x41420082 0x41420083 0x4D420020 0x4D5E0021 0x40460004 0x405F0001 0x40420082 0x40420083
// EXPECT_WORDS: 0x4C420020 0x4C5E0021 0x4D850420 0x4D850421 0x4C850420 0x4C850421
int main() {
#if defined(__POWERPC__)
    asm {
        bc 12,2,Pa0
    Pa0:
    Pa1:
        bc 4,31,Pa1
        bcl 20,0,Pa2
        nop
    Pa2:
        bca 12,0,0x100
        bcla 16,0,0x7FFC
        bclr 20,0
        bclr 12,30
        bclrl 20,0
        bclrl 12,30
        bcctr 20,0
        bcctr 12,30
        bcctrl 20,0
        bcctrl 12,30
        blr
        blrl
        bctr
        bctrl
        blt Pa17
    Pa17:
    Pa18:
        nop
        blt cr7,Pa18
        bltl cr1,Pa19
    Pa19:
        blta 0x40
        bltla cr2,0x40
        bltlr
        bltlr cr3
        bltlrl
        bltlrl cr3
        bltctr
        bltctr cr3
        bltctrl
        bltctrl cr3
        ble Pa30
    Pa30:
    Pa31:
        nop
        ble cr7,Pa31
        blel cr1,Pa32
    Pa32:
        blea 0x40
        blela cr2,0x40
        blelr
        blelr cr3
        blelrl
        blelrl cr3
        blectr
        blectr cr3
        blectrl
        blectrl cr3
        beq Pa43
    Pa43:
    Pa44:
        nop
        beq cr7,Pa44
        beql cr1,Pa45
    Pa45:
        beqa 0x40
        beqla cr2,0x40
        beqlr
        beqlr cr3
        beqlrl
        beqlrl cr3
        beqctr
        beqctr cr3
        beqctrl
        beqctrl cr3
        bge Pa56
    Pa56:
    Pa57:
        nop
        bge cr7,Pa57
        bgel cr1,Pa58
    Pa58:
        bgea 0x40
        bgela cr2,0x40
        bgelr
        bgelr cr3
        bgelrl
        bgelrl cr3
        bgectr
        bgectr cr3
        bgectrl
        bgectrl cr3
        bgt Pa69
    Pa69:
    Pa70:
        nop
        bgt cr7,Pa70
        bgtl cr1,Pa71
    Pa71:
        bgta 0x40
        bgtla cr2,0x40
        bgtlr
        bgtlr cr3
        bgtlrl
        bgtlrl cr3
        bgtctr
        bgtctr cr3
        bgtctrl
        bgtctrl cr3
        bnl Pa82
    Pa82:
    Pa83:
        nop
        bnl cr7,Pa83
        bnll cr1,Pa84
    Pa84:
        bnla 0x40
        bnlla cr2,0x40
        bnllr
        bnllr cr3
        bnllrl
        bnllrl cr3
        bnlctr
        bnlctr cr3
        bnlctrl
        bnlctrl cr3
        bne Pa95
    Pa95:
    Pa96:
        nop
        bne cr7,Pa96
        bnel cr1,Pa97
    Pa97:
        bnea 0x40
        bnela cr2,0x40
        bnelr
        bnelr cr3
        bnelrl
        bnelrl cr3
        bnectr
        bnectr cr3
        bnectrl
        bnectrl cr3
        bng Pa108
    Pa108:
    Pa109:
        nop
        bng cr7,Pa109
        bngl cr1,Pa110
    Pa110:
        bnga 0x40
        bngla cr2,0x40
        bnglr
        bnglr cr3
        bnglrl
        bnglrl cr3
        bngctr
        bngctr cr3
        bngctrl
        bngctrl cr3
        bso Pa121
    Pa121:
    Pa122:
        nop
        bso cr7,Pa122
        bsol cr1,Pa123
    Pa123:
        bsoa 0x40
        bsola cr2,0x40
        bsolr
        bsolr cr3
        bsolrl
        bsolrl cr3
        bsoctr
        bsoctr cr3
        bsoctrl
        bsoctrl cr3
        bns Pa134
    Pa134:
    Pa135:
        nop
        bns cr7,Pa135
        bnsl cr1,Pa136
    Pa136:
        bnsa 0x40
        bnsla cr2,0x40
        bnslr
        bnslr cr3
        bnslrl
        bnslrl cr3
        bnsctr
        bnsctr cr3
        bnsctrl
        bnsctrl cr3
        bun Pa147
    Pa147:
    Pa148:
        nop
        bun cr7,Pa148
        bunl cr1,Pa149
    Pa149:
        buna 0x40
        bunla cr2,0x40
        bunlr
        bunlr cr3
        bunlrl
        bunlrl cr3
        bunctr
        bunctr cr3
        bunctrl
        bunctrl cr3
        bnu Pa160
    Pa160:
    Pa161:
        nop
        bnu cr7,Pa161
        bnul cr1,Pa162
    Pa162:
        bnua 0x40
        bnula cr2,0x40
        bnulr
        bnulr cr3
        bnulrl
        bnulrl cr3
        bnuctr
        bnuctr cr3
        bnuctrl
        bnuctrl cr3
    Pa173:
        bdnz Pa173
        bdnzl Pa174
    Pa174:
        bdnza 0x80
        bdnzla 0x80
        bdnzlr
        bdnzlrl
    Pa179:
        bdz Pa179
        bdzl Pa180
    Pa180:
        bdza 0x80
        bdzla 0x80
        bdzlr
        bdzlrl
        bt 6,Pa185
    Pa185:
    Pa186:
        btl 31,Pa186
        bta 2,0x80
        btla 2,0x80
        btlr 2
        btlrl 30
        bf 6,Pa191
    Pa191:
    Pa192:
        bfl 31,Pa192
        bfa 2,0x80
        bfla 2,0x80
        bflr 2
        bflrl 30
        bdnzt 6,Pa197
    Pa197:
    Pa198:
        bdnztl 31,Pa198
        bdnzta 2,0x80
        bdnztla 2,0x80
        bdnztlr 2
        bdnztlrl 30
        bdnzf 6,Pa203
    Pa203:
    Pa204:
        bdnzfl 31,Pa204
        bdnzfa 2,0x80
        bdnzfla 2,0x80
        bdnzflr 2
        bdnzflrl 30
        bdzt 6,Pa209
    Pa209:
    Pa210:
        bdztl 31,Pa210
        bdzta 2,0x80
        bdztla 2,0x80
        bdztlr 2
        bdztlrl 30
        bdzf 6,Pa215
    Pa215:
    Pa216:
        bdzfl 31,Pa216
        bdzfa 2,0x80
        bdzfla 2,0x80
        bdzflr 2
        bdzflrl 30
        btctr 5
        btctrl 5
        bfctr 5
        bfctrl 5
    }
#endif
    return 0;
}
