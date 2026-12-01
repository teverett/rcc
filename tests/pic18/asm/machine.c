// PIC18 machine control: NOP, SLEEP, CLRWDT and RESET. RESET restarts the program, which keeps
// running from the reset vector while RAM outside the globals (a marker at 0x150, bank 1) survives,
// so the program resets itself once and then carries on. With the watchdog enabled in software
// (WDTCON<SWDTEN>, 0xFD1), SLEEP ends when it times out, leaving RCON<PD> and RCON<TO> (bits 2 and
// 3 of 0xFD0) clear; CLRWDT sets both again. The skipped block holds the words EXPECT_WORDS checks
// (from tests/isa/pic18.txt); the rest runs on gpsim, and each check contributes one result bit.
// EXPECT_WORDS: 0x0000 0x0003 0x0004 0x00FF
// EXPECT: 15
unsigned char v0, v1, v2, v3;
int main() {
#if defined(__PIC18__)
    asm {
        goto skip
        nop
        sleep
        clrwdt
        reset
skip:
        movff 0x150, g_v3
        movlw 0xA7
        cpfseq g_v3
        bra first
        bra after
first:
        movlb 1
        movwf 0x50, banked
        movlb 0
        reset
        setf g_v0
        bra cont
after:
        movlb 1
        clrf 0x50, banked
        movlb 0
        incf g_v0, f
cont:
        bsf 0xFD1, 0
        sleep
        bcf 0xFD1, 0
        nop
        clrf g_v1
        btfss 0xFD0, 2
        incf g_v1, f
        btfss 0xFD0, 3
        incf g_v1, f
        clrwdt
        clrf g_v2
        btfsc 0xFD0, 2
        incf g_v2, f
        clrf g_v3
        btfsc 0xFD0, 3
        incf g_v3, f
    }
#endif
    return (v0 == 1) + (v1 == 2) * 2 + (v2 == 1) * 4 + (v3 == 1) * 8;
}
