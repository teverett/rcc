// PDP-1 paper tape reader, run on open-simh's pdp1 with bytes appended after the program on the
// boot tape: rpa i reads one line into IO (0x41 -> 0101), rpb i assembles three channel-8 lines
// into one word (0x81 0x82 0x83 -> 010203), and rpa without wait fills the reader buffer, which
// rrb moves to IO once cks shows status bit 1 (polled with ril and spi i). Result = sum.
// PTR_APPEND: 0x41 0x81 0x82 0x83 0x07
// EXPECT_WORDS: 600006 000000 000000 730001 320004 730002 320005 720001 720033 662001
// EXPECT_WORDS: 652000 600013 720030
// EXPECT_REG: AC 010313
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp rd_go
rd_x:   0
rd_y:   0
rd_go:  rpa i
        dio rd_x
        rpb i
        dio rd_y
        rpa
rd_w:   cks
        ril 1
        spi i
        jmp rd_w
        rrb
        dio G_r
        lac G_r
        add rd_x
        add rd_y
        dac G_r
    }
#endif
    return r;
}
