// PDP-7 operate-group skips, run on open-simh's pdp7. Each skip is followed by `isz` of its own
// counter (cleared first), so a counter is 0 when its skip was taken and 1 when it wasn't.
// Combined skips with bit 8 clear skip on the OR of their conditions (sza snl, sma sza snl);
// with bit 8 set, only on the AND (sna szl, spa sna szl), as the handbook describes.
// EXPECT_WORDS: 750000 740200 440250 741200 440251 750001 740100 440252 741100 440253
// EXPECT_WORDS: 744002 750010 741100 440254 744002 740400 440255 741400 440256
// EXPECT_WORDS: 741000 440257 740600 440260 741600 440261
// EXPECT_WORDS: 754000 740700 440262 744002 750010 741700 440263
// EXPECT_REG: 250 000000
// EXPECT_REG: 251 000001
// EXPECT_REG: 252 000000
// EXPECT_REG: 253 000001
// EXPECT_REG: 254 000000
// EXPECT_REG: 255 000000
// EXPECT_REG: 256 000001
// EXPECT_REG: 257 000000
// EXPECT_REG: 260 000000
// EXPECT_REG: 261 000001
// EXPECT_REG: 262 000000
// EXPECT_REG: 263 000000
int main() {
#if defined(__PDP7__)
    asm {
        dzm 0250
        dzm 0251
        dzm 0252
        dzm 0253
        dzm 0254
        dzm 0255
        dzm 0256
        dzm 0257
        dzm 0260
        dzm 0261
        dzm 0262
        dzm 0263
        cla
        sza
        isz 0250
        sna
        isz 0251
        clc
        sma
        isz 0252
        spa
        isz 0253
        stl
        glk
        spa
        isz 0254
        stl
        snl
        isz 0255
        szl
        isz 0256
        skp
        isz 0257
        sza snl
        isz 0260
        sna szl
        isz 0261
        cla cll
        sma sza snl
        isz 0262
        stl
        glk
        spa sna szl
        isz 0263
    }
#endif
    return 0;
}
