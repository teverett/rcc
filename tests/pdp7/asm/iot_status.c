// PDP-7 program interrupt and status IOTs, run on open-simh's pdp7. caf clears all flags; iors
// reads the status word, whose bit 0 is "program interrupt on" (handbook Figure 16): 0411 = iors
// after ion xor iors before it, 0412 = the same after iof. skp7 ("skip if processor is a PDP-7")
// and tts ("skip if KSR 33 is connected") both skip, leaving their counters 0413/0414 at 0.
// EXPECT_WORDS: 703302 700314 040410 700042 740000 700314 240410 040411
// EXPECT_WORDS: 700002 700314 240410 040412 140413 140414 703341 440413 703301 440414
// EXPECT_REG: 411 400000
// EXPECT_REG: 412 000000
// EXPECT_REG: 413 000000
// EXPECT_REG: 414 000000
// EXPECT_REG: ION 0
int main() {
#if defined(__PDP7__)
    asm {
        caf
        iors
        dac 0410
        ion
        nop
        iors
        xor 0410
        dac 0411
        iof
        iors
        xor 0410
        dac 0412
        dzm 0413
        dzm 0414
        skp7
        isz 0413
        tts
        isz 0414
    }
#endif
    return 0;
}
