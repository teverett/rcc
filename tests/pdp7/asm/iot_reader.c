// PDP-7 perforated tape reader, run on open-simh's pdp7 with a tape of 'A', 'B' and three
// binary frames 201 202 203. rsa reads one 8-bit character, rsf skips once it is in the buffer,
// rrb reads it (clearing AC first) and rcf ORs it into AC; rsb assembles three 6-bit binary
// frames (channel 8 punched) into one word.
// EXPECT_WORDS: 700104 700101
// EXPECT_WORDS: 700112 040430 700104 700101
// PTR: 41 42 81 82 83
// EXPECT_REG: 430 000101
// EXPECT_REG: 431 000102
// EXPECT_REG: 432 010203
int main() {
#if defined(__PDP7__)
    asm {
        rsa
        rsf
        jmp .-1
        rrb
        dac 0430
        rsa
        rsf
        jmp .-1
        cla
        rcf
        dac 0431
        rsb
        rsf
        jmp .-1
        rrb
        dac 0432
    }
#endif
    return 0;
}
